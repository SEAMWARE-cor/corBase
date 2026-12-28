//
// FILE            corCoTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <pthread.h>                    // pthread_create, pthread_join
#include <signal.h>                     // SIGSEGV, SIGBUS
#include <stdint.h>                     // uint64_t
#include <sys/mman.h>                   // MAP_FAILED
#include <sys/wait.h>                   // waitpid
#include <unistd.h>                     // fork, _exit

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corCo.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



static int coSteps;

static void coCounter(void* arg)
{
  int* nP = (int*) arg;

  for (int i = 0; i < *nP; i++)
  {
    coSteps += 1;
    corCoYield();
  }
}

static double coFloat(double x)                // floating point both sides of a switch
{
  double r = x * 1.5;
  corCoYield();
  return r + x / 3.0;
}

static void coFloatFn(void* arg)
{
  double* dP = (double*) arg;
  *dP = coFloat(*dP);
}

static CorCo* coInnerP;
static int    coOrder[8];
static int    coOrderN;

static void coInner(void* arg)
{
  (void) arg;
  coOrder[coOrderN++] = 2;
  corCoYield();                                // back to the OUTER coroutine, not to main
  coOrder[coOrderN++] = 4;
}

static void coOuter(void* arg)
{
  (void) arg;
  coOrder[coOrderN++] = 1;
  coInnerP = corCoCreate(coInner, NULL);
  corCoResume(coInnerP);
  coOrder[coOrderN++] = 3;
  corCoResume(coInnerP);                       // inner finishes
  coOrder[coOrderN++] = 5;
}

__attribute__((noinline)) static int coDeep(int n)   // ~1 KiB a frame, kept: pad is read after the call
{
  volatile char pad[1000];
  pad[0] = (char) n;
  if (n == 0)
    return 0;
  int r = coDeep(n - 1);
  return r + 1 + (pad[0] - (char) n);
}

static void coDeepFn(void* arg)
{
  *(int*) arg = coDeep(*(int*) arg);
}

static void coRunaway(void* arg)
{
  (void) arg;
  coDeep(1000000);                             // far past the stack: the guard page
}

static void coSelf(void* arg)
{
  *(CorCo**) arg = corCoCurrent();
}

static void coNothing(void* arg)
{
  (void) arg;
}

static void coPingPong(void* arg)
{
  long n = *(long*) arg;
  for (long i = 0; i < n; i++)
    corCoYield();
}


COR_TEST(yieldAndResume)                                                 // the resumer gets control back at each yield; the end is said once
{
  int    n       = 3;
  int    results = 0;
  CorCo* coP     = corCoCreate(coCounter, &n);

  while (corCoResume(coP) == false)
    results = results * 10 + coSteps;

  COR_CHECK_INT(results, 123);
  COR_CHECK_INT(coSteps, 3);
}


COR_TEST(theResumersRegisters)                                           // callee-saved, in a loop the compiler keeps there: they survive
{
  uint64_t a = 0x1111, b = 0x2222, c = 0x3333, d = 0x4444, e = 0x5555;
  int      n   = 1000;
  CorCo*   coP = corCoCreate(coCounter, &n);

  for (int i = 0; corCoResume(coP) == false; i++)
  {
    a = a * 3 + i; b ^= a; c += b; d = d * 7 + c; e -= d;
  }

  uint64_t a2 = 0x1111, b2 = 0x2222, c2 = 0x3333, d2 = 0x4444, e2 = 0x5555;

  for (int i = 0; i < 1000; i++)
  {
    a2 = a2 * 3 + i; b2 ^= a2; c2 += b2; d2 = d2 * 7 + c2; e2 -= d2;
  }

  COR_CHECK((a == a2) && (b == b2) && (c == c2) && (d == d2) && (e == e2));
}


COR_TEST(floatingPoint)                                                  // on both sides of a switch
{
  double x   = 4.0;
  double y   = 2.5;
  CorCo* coP = corCoCreate(coFloatFn, &x);

  corCoResume(coP);
  y = y * 3.0;                                                           // the resumer uses the registers meanwhile
  corCoResume(coP);
  COR_CHECK(x == 4.0 * 1.5 + 4.0 / 3.0);
  COR_CHECK(y == 7.5);
}


COR_TEST(nested)                                                         // a coroutine resumes another, whose yield goes back to it
{
  CorCo* coP = corCoCreate(coOuter, NULL);

  COR_CHECK(corCoResume(coP) == true);
  COR_CHECK_INT(coOrderN, 5);
  for (int i = 0; i < 5; i++)
    COR_CHECK_INT(coOrder[i], i + 1);
}


COR_TEST(current)                                                        // the coroutine inside, NULL outside
{
  CorCo* seen    = NULL;
  CorCo* created = corCoCreate(coSelf, &seen);

  COR_CHECK(corCoCurrent() == NULL);
  corCoResume(created);
  COR_CHECK(seen == created);
  COR_CHECK(corCoCurrent() == NULL);
}


COR_TEST(yieldOutside)                                                   // does nothing
{
  corCoYield();
  COR_CHECK(corCoCurrent() == NULL);
}


static void coDestroysItself(void* arg)
{
  corCoDestroy(corCoCurrent());
  *(int*) arg = 1;
}


COR_TEST(notToBeDestroyed)                                               // none, and the one that runs
{
  int ran = 0;

  corCoDestroy(NULL);
  COR_CHECK(corCoResume(corCoCreate(coDestroysItself, &ran)) == true);
  COR_CHECK_INT(ran, 1);
}


COR_TEST(userData)
{
  int    n    = 1;
  int    data = 7;
  CorCo* coP  = corCoCreate(coCounter, &n);

  COR_CHECK(corCoUserData(coP) == NULL);
  corCoUserDataSet(coP, &data);
  corCoResume(coP);
  COR_CHECK(corCoUserData(coP) == &data);
  corCoResume(coP);

  coP = corCoCreate(coCounter, &n);                                      // the same stack again: nothing of the one before
  COR_CHECK(corCoUserData(coP) == NULL);
  corCoDestroy(coP);
}


COR_TEST(destroyed)                                                      // half way: its stack is the next one's
{
  int n = 1000;

  for (int i = 0; i < 20000; i++)                                        // 5 GiB of address space, were they not given back
  {
    CorCo* coP = corCoCreate(coCounter, &n);

    if (coP == NULL)
    {
      COR_CHECK(coP != NULL);
      return;
    }
    corCoResume(coP);
    corCoDestroy(coP);
  }
  COR_CHECK_INT(coSteps, 20000);
}


COR_TEST(manyAtOnce)                                                     // more than the pool keeps
{
  static CorCo* coV[500];
  int           n = 1;

  for (int i = 0; i < 500; i++)
  {
    coV[i] = corCoCreate(coCounter, &n);
    COR_CHECK((coV[i] != NULL) && (corCoResume(coV[i]) == false));
  }
  COR_CHECK_INT(coSteps, 500);
  for (int i = 0; i < 500; i++)
    COR_CHECK(corCoResume(coV[i]) == true);
}


COR_TEST(deepInTheStack)                                                 // 200 frames of ~1 KiB - an address sanitizer's are larger
{
#if defined(__SANITIZE_ADDRESS__)
  int    depth = 50;
#else
  int    depth = 200;
#endif
  int    asked = depth;
  CorCo* coP   = corCoCreate(coDeepFn, &depth);

  COR_CHECK_INT(corCoStackSize(), 256 * 1024);
  corCoResume(coP);
  COR_CHECK_INT(depth, asked);
}


COR_TEST(theGuardPage)                                                   // an overflow is a signal, not a write into the next stack
{
  pid_t pid = fork();

  if (pid == 0)
  {
    signal(SIGSEGV, SIG_DFL);                                            // a sanitizer has its own handler
    signal(SIGBUS,  SIG_DFL);
    corCoResume(corCoCreate(coRunaway, NULL));
    _exit(0);                                                            // not reached
  }

  int status = 0;
  waitpid(pid, &status, 0);

#if defined(__APPLE__)
  int expected = SIGBUS;
#else
  int expected = SIGSEGV;
#endif

  COR_CHECK(WIFSIGNALED(status));
  COR_CHECK_INT(WTERMSIG(status), expected);
}


COR_TEST(aHundredThousand)                                               // created and finished, on the same few stacks
{
  for (int i = 0; i < 100000; i++)
  {
    if (corCoResume(corCoCreate(coNothing, NULL)) == false)
      COR_CHECK(false);
  }
  COR_CHECK(corCoCurrent() == NULL);
}


COR_TEST(aMillionSwitches)
{
  long   rounds  = 1000000;
  long   resumed = 0;
  CorCo* coP     = corCoCreate(coPingPong, &rounds);

  while (corCoResume(coP) == false)
    ++resumed;
  COR_CHECK_INT(resumed, 1000000);
}


#if defined(__linux__)
static int unmapped;

static void* noMemory(size_t size)                          { (void) size; return NULL; }
static int   noProtection(void* p, size_t size, int prot)   { (void) p; (void) size; (void) prot; return -1; }
static int   unmapCount(void* p, size_t size)               { ++unmapped; return __real_munmap(p, size); }

static void* noMapping(void* p, size_t size, int prot, int flags, int fd, off_t offset)
{
  (void) p; (void) size; (void) prot; (void) flags; (void) fd; (void) offset;
  return MAP_FAILED;
}


COR_TEST(noRoomForAnother)                                               // NULL, and nothing left behind
{
  mallocMock = noMemory;
  COR_CHECK(corCoCreate(coNothing, NULL) == NULL);
  mallocMock = NULL;

  mmapMock = noMapping;
  COR_CHECK(corCoCreate(coNothing, NULL) == NULL);
  mmapMock = NULL;

  munmapMock   = unmapCount;
  mprotectMock = noProtection;                                           // no guard page: no stack
  COR_CHECK(corCoCreate(coNothing, NULL) == NULL);
  COR_CHECK_INT(unmapped, 1);
  mprotectMock = NULL;

  CorCo* coP = corCoCreate(coNothing, NULL);
  COR_CHECK((coP != NULL) && (corCoResume(coP) == true));
}


static void* threadOfThree(void* arg)
{
  CorCo* coV[3];

  for (int i = 0; i < 3; i++)
    coV[i] = corCoCreate(coNothing, arg);
  for (int i = 0; i < 3; i++)
    corCoResume(coV[i]);
  return NULL;
}


COR_TEST(aThreadThatEnds)                                                // gives its stacks back
{
  pthread_t tid;

  munmapMock = unmapCount;
  COR_CHECK_INT(pthread_create(&tid, NULL, threadOfThree, NULL), 0);
  pthread_join(tid, NULL);
  COR_CHECK_INT(unmapped, 3);
}
#endif
