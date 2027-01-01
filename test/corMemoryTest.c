//
// FILE            corMemoryTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2027 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <errno.h>                      // errno, ENOMEM
#include <pthread.h>                    // pthread_create, pthread_join
#include <stdatomic.h>                  // atomic_int
#include <stdint.h>                     // SIZE_MAX
#include <stdlib.h>                     // free
#include <string.h>                     // memcmp, strcmp
#include <unistd.h>                     // usleep

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corMemory.h"



COR_TEST(asTheSystemsWhenThereIsMemory)
{
  char  zero[64] = { 0 };
  char* p        = (char*) corMalloc(16);

  COR_CHECK(p != NULL);
  memcpy(p, "0123456789abcde", 16);

  p = (char*) corRealloc(p, 4096);
  COR_CHECK_STR(p, "0123456789abcde");
  free(p);

  p = (char*) corCalloc(4, 16);
  COR_CHECK(memcmp(p, zero, 64) == 0);
  free(p);

  p = corStrdup("a string");
  COR_CHECK_STR(p, "a string");
  free(p);

  p = corStrdup("");
  COR_CHECK_STR(p, "");
  free(p);

  COR_CHECK(corMemoryShort() == false);
}



#if defined(__linux__)
#include "mocks.h"

static atomic_int fails;                // so many allocations fail, all that are made with 'size' bytes or more
static atomic_int calls;
static atomic_int shortSeen;
static size_t     from;
static int        gaveUp;
static size_t     gaveUpSize;
static int        gaveUpMs;

static bool failing(size_t size)
{
  if (size < from)
    return false;

  atomic_fetch_add(&calls, 1);
  if (corMemoryShort() == true)
    atomic_fetch_add(&shortSeen, 1);

  if (atomic_load(&fails) <= 0)
    return false;

  atomic_fetch_sub(&fails, 1);
  errno = ENOMEM;
  return true;
}

static void* mallocFails(size_t size)               { return failing(size) ? NULL : __real_malloc(size); }
static void* callocFails(size_t n, size_t size)     { return failing(n * size) ? NULL : __real_calloc(n, size); }
static void* reallocFails(void* p, size_t size)     { return failing(size) ? NULL : __real_realloc(p, size); }

static void giveUp(size_t size, int waitedMs)
{
  ++gaveUp;
  gaveUpSize = size;
  gaveUpMs   = waitedMs;
}

static void set(int maxMs, int failures)
{
  atomic_store(&fails, failures);
  atomic_store(&calls, 0);
  atomic_store(&shortSeen, 0);
  from    = 1000;
  gaveUp  = 0;
  mallocMock  = mallocFails;
  callocMock  = callocFails;
  reallocMock = reallocFails;
  corMemoryWaitSet(maxMs, 1024 * 1024, giveUp);
}

static void unset(void)
{
  mallocMock  = NULL;
  callocMock  = NULL;
  reallocMock = NULL;
  corMemoryWaitSet(0, 0, NULL);
}



COR_TEST(nullAtOnceWithoutCorMemoryWaitSet)
{
  set(0, 1);
  COR_CHECK(corMalloc(1000) == NULL);
  COR_CHECK_INT(atomic_load(&calls), 1);
  COR_CHECK_INT(gaveUp, 0);
  unset();
}



COR_TEST(waitsUntilThereIsMemory)
{
  char  zero[1000] = { 0 };
  char* p;

  set(5000, 3);
  p = (char*) corMalloc(1000);
  COR_CHECK(p != NULL);
  COR_CHECK_INT(atomic_load(&calls), 4);
  COR_CHECK_INT(atomic_load(&shortSeen), 3);        // all but the first try: memory is short
  COR_CHECK(corMemoryShort() == false);             // and now it is not

  memcpy(p, "what was there", 15);
  set(5000, 3);
  p = (char*) corRealloc(p, 2000);
  COR_CHECK_STR(p, "what was there");
  COR_CHECK_INT(atomic_load(&calls), 4);
  free(p);

  set(5000, 3);
  p = (char*) corCalloc(10, 100);
  COR_CHECK((p != NULL) && (memcmp(p, zero, 1000) == 0));
  COR_CHECK_INT(atomic_load(&calls), 4);
  free(p);

  COR_CHECK_INT(gaveUp, 0);
  unset();
}



COR_TEST(givesUpAfterTheTime)
{
  char* oldP = (char*) corStrdup("still here");

  set(60, 1000000);
  errno = 0;
  COR_CHECK(corRealloc(oldP, 1000) == NULL);
  COR_CHECK_INT(errno, ENOMEM);
  COR_CHECK_INT(gaveUp, 1);
  COR_CHECK_INT(gaveUpSize, 1000);
  COR_CHECK(gaveUpMs >= 60);
  COR_CHECK_STR(oldP, "still here");
  COR_CHECK(corMemoryShort() == false);
  unset();
  free(oldP);
}



COR_TEST(aHugeOneNeverWaits)
{
  set(5000, 1000000);
  COR_CHECK(corMalloc(1024 * 1024 + 1) == NULL);
  COR_CHECK_INT(atomic_load(&calls), 1);
  COR_CHECK_INT(atomic_load(&shortSeen), 0);
  COR_CHECK_INT(gaveUp, 0);
  unset();

  corMemoryWaitSet(5000, SIZE_MAX, NULL);
  volatile size_t many = SIZE_MAX / 2;
  COR_CHECK(corCalloc(many, 4) == NULL);            // the product is no size_t: nothing to wait for
  corMemoryWaitSet(0, 0, NULL);
}



static void* allocates(void* arg)
{
  (void) arg;
  return corMalloc(1000);
}



COR_TEST(manyThreadsWaitAndAllGetTheirs)
{
  pthread_t tV[8];

  set(5000, 1000000);
  for (int ix = 0; ix < 8; ix++)
    pthread_create(&tV[ix], NULL, allocates, NULL);

  for (int ms = 0; (ms < 4000) && (atomic_load(&corMemoryWaiting) < 8); ms++)
    usleep(1000);
  COR_CHECK_INT(atomic_load(&corMemoryWaiting), 8);

  usleep(150 * 1000);                               // long enough for the line in the log
  atomic_store(&fails, 0);                          // memory is freed

  for (int ix = 0; ix < 8; ix++)
  {
    void* p = NULL;
    pthread_join(tV[ix], &p);
    COR_CHECK(p != NULL);
    free(p);
  }

  COR_CHECK_INT(atomic_load(&corMemoryWaiting), 0);
  COR_CHECK_INT(gaveUp, 0);
  unset();
}
#endif
