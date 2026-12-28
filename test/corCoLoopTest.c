//
// FILE            corCoLoopTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <errno.h>                      // errno, ECANCELED
#include <poll.h>                       // POLLIN
#include <pthread.h>                    // pthread_mutex_*
#include <time.h>                       // clock_gettime
#include <unistd.h>                     // pipe, read, write, usleep

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corCo.h"
#include "corBase/corCoLoop.h"
#include "corBase/corLinux.h"           // epoll_create1, epoll_wait (macOS: kqueue)

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



static double nowSeconds(void)
{
  struct timespec ts;

  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9;
}



// -----------------------------------------------------------------------------
//
// loopRun - the loop: until *doneP is not zero, 5 s at most
//
static void loopRun(int efd, volatile int* doneP)
{
  struct epoll_event evV[8];
  double             t0 = nowSeconds();

  while ((*doneP == 0) && ((nowSeconds() - t0) < 5.0))
  {
    int n = epoll_wait(efd, evV, 8, corCoLoopTimeoutMs());

    for (int i = 0; i < n; i++)
      corCoLoopEvent(evV[i].data.ptr, evV[i].events);
    corCoLoopExpire();
  }
}



static int loopNew(void)
{
  int efd = epoll_create1(0);

  COR_CHECK(efd >= 0);
  corCoLoopInit(efd);
  return efd;
}



// -----------------------------------------------------------------------------
//
// corCoLoopWait
//
static int  waitPipe[2];
static int  waitR;
static int  waitRevents;
static char waitByte;
static int  waitMs;
static int  done;

static void coReader(void* arg)
{
  short  revents = 0;
  double t0      = nowSeconds();

  waitR       = corCoLoopWait(waitPipe[0], POLLIN, *(int*) arg, &revents);
  waitRevents = revents;
  waitMs      = (int) ((nowSeconds() - t0) * 1000);
  if (waitR == 1)
    (void) !read(waitPipe[0], &waitByte, 1);
  done = 1;
}


COR_TEST(waitsForASocket)
{
  int efd     = loopNew();
  int timeout = 4000;

  COR_CHECK_INT(pipe(waitPipe), 0);
  corCoLoopResume(corCoCreate(coReader, &timeout));                      // starts, and yields at its wait
  COR_CHECK_INT(done, 0);
  COR_CHECK((corCoLoopTimeoutMs() > 3000) && (corCoLoopTimeoutMs() <= 4000));

  (void) !write(waitPipe[1], "x", 1);
  loopRun(efd, &done);

  COR_CHECK_INT(waitR, 1);
  COR_CHECK((waitRevents & POLLIN) != 0);
  COR_CHECK_INT(waitByte, 'x');
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);                               // nothing left waiting
}


COR_TEST(aSocketThatNeverIsReady)
{
  int efd     = loopNew();
  int timeout = 50;

  COR_CHECK_INT(pipe(waitPipe), 0);
  corCoLoopResume(corCoCreate(coReader, &timeout));
  loopRun(efd, &done);

  COR_CHECK_INT(waitR, 0);
  COR_CHECK((waitMs >= 45) && (waitMs < 4000));
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);
}


COR_TEST(waitOutsideACoroutine)                                          // poll(), right here
{
  short revents = 0;

  COR_CHECK_INT(pipe(waitPipe), 0);
  COR_CHECK_INT(corCoLoopWait(waitPipe[0], POLLIN, 0, &revents), 0);
  (void) !write(waitPipe[1], "x", 1);
  COR_CHECK_INT(corCoLoopWait(waitPipe[0], POLLIN, 1000, &revents), 1);
  COR_CHECK((revents & POLLIN) != 0);
}


static void coSleeper(void* arg)
{
  double t0 = nowSeconds();

  (void) arg;
  waitR  = corCoLoopWait(-1, 0, 50, NULL);
  waitMs = (int) ((nowSeconds() - t0) * 1000);
  done   = 1;
}


COR_TEST(aTimer)                                                         // a wait for no socket (-1)
{
  int efd = loopNew();

  corCoLoopResume(corCoCreate(coSleeper, NULL));
  loopRun(efd, &done);

  COR_CHECK_INT(waitR, 0);
  COR_CHECK((waitMs >= 45) && (waitMs < 4000));
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);
}


static int  wokenV[3];
static int  wokenN;

static void coTimer(void* arg)
{
  int ms = *(int*) arg;

  corCoLoopWait(-1, 0, ms, NULL);
  wokenV[wokenN++] = ms;
  done = (wokenN == 3);
}


COR_TEST(theNearestDeadlineFirst)
{
  int efd = loopNew();
  int msV[] = { 90, 30, 60 };

  for (int i = 0; i < 3; i++)
    corCoLoopResume(corCoCreate(coTimer, &msV[i]));
  COR_CHECK((corCoLoopTimeoutMs() >= 0) && (corCoLoopTimeoutMs() <= 31));
  loopRun(efd, &done);

  COR_CHECK_INT(wokenV[0], 30);
  COR_CHECK_INT(wokenV[1], 60);
  COR_CHECK_INT(wokenV[2], 90);
}


COR_TEST(anEventThatIsNotAWaits)                                         // the application's own fd in the same epoll
{
  int own;

  loopNew();
  COR_CHECK(corCoLoopEvent(&own, EPOLLIN) == false);
}


static int hooks;

static void hook(void)
{
  ++hooks;
}


COR_TEST(theResumeHook)                                                  // each time a coroutine gives control back
{
  int efd = loopNew();

  corCoLoopResumeHookSet(hook);
  corCoLoopResume(corCoCreate(coSleeper, NULL));
  COR_CHECK_INT(hooks, 1);
  loopRun(efd, &done);
  COR_CHECK_INT(hooks, 2);
}



// -----------------------------------------------------------------------------
//
// corCoBlocking - a blocking call on a thread of its own; the loop goes on meanwhile
//
static double blockT0;
static int    blockDoneMs;
static int    blockTimerMs;
static int    blockRan;

static void sleep200(void* arg)
{
  usleep(200 * 1000);
  *(int*) arg += 1;
}

static void coBlocker(void* arg)
{
  (void) arg;
  corCoBlocking(sleep200, &blockRan);
  blockDoneMs = (int) ((nowSeconds() - blockT0) * 1000);
}

static void coBlockTimer(void* arg)
{
  (void) arg;
  corCoLoopWait(-1, 0, 50, NULL);
  blockTimerMs = (int) ((nowSeconds() - blockT0) * 1000);
}


COR_TEST(blocking)
{
  int efd = loopNew();

  blockT0 = nowSeconds();
  corCoLoopResume(corCoCreate(coBlocker, NULL));
  corCoLoopResume(corCoCreate(coBlockTimer, NULL));
  loopRun(efd, &blockDoneMs);

  COR_CHECK_INT(blockRan, 1);
  COR_CHECK(blockDoneMs >= 195);
  COR_CHECK((blockTimerMs >= 45) && (blockTimerMs < blockDoneMs));       // the other coroutine did not wait for the call
}


COR_TEST(blockingOutsideACoroutine)                                      // a plain call
{
  corCoBlocking(sleep200, &blockRan);
  COR_CHECK_INT(blockRan, 1);
}



// -----------------------------------------------------------------------------
//
// corCoMutexLock - two coroutines of one thread take one mutex, the first waits with it held
//
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static int             mutexOrder[4];
static int             mutexN;

static void coMutexHolder(void* arg)
{
  (void) arg;
  corCoMutexLock(&mutex);
  mutexOrder[mutexN++] = 1;
  corCoLoopWait(-1, 0, 50, NULL);                                        // with the mutex held, as a database call does
  mutexOrder[mutexN++] = 2;
  pthread_mutex_unlock(&mutex);
}

static void coMutexWanter(void* arg)
{
  (void) arg;
  corCoMutexLock(&mutex);                                                // a pthread_mutex_lock here: the thread hangs
  mutexOrder[mutexN++] = 3;
  pthread_mutex_unlock(&mutex);
  done = 1;
}


COR_TEST(mutexHeldAcrossAWait)
{
  int efd = loopNew();

  corCoLoopResume(corCoCreate(coMutexHolder, NULL));
  corCoLoopResume(corCoCreate(coMutexWanter, NULL));
  loopRun(efd, &done);

  COR_CHECK_INT(mutexN, 3);
  for (int i = 0; i < 3; i++)
    COR_CHECK_INT(mutexOrder[i], i + 1);
}


static void* mutexThread(void* arg)
{
  pthread_mutex_lock(&mutex);
  *(volatile int*) arg = 1;
  usleep(50 * 1000);
  mutexOrder[mutexN++] = 1;
  pthread_mutex_unlock(&mutex);
  return NULL;
}


COR_TEST(mutexOfAnotherThread)                                           // outside a coroutine: waited for
{
  pthread_t    tid;
  volatile int taken = 0;

  COR_CHECK_INT(pthread_create(&tid, NULL, mutexThread, (void*) &taken), 0);
  while (taken == 0)
    usleep(1000);
  corCoMutexLock(&mutex);
  COR_CHECK_INT(mutexN, 1);
  pthread_mutex_unlock(&mutex);
  pthread_join(tid, NULL);
}


COR_TEST(mutexOutsideACoroutine)                                         // pthread_mutex_lock
{
  corCoMutexLock(&mutex);
  COR_CHECK(pthread_mutex_trylock(&mutex) != 0);
  pthread_mutex_unlock(&mutex);
}



// -----------------------------------------------------------------------------
//
// corCoLoopPark / corCoLoopWake
//
static void* parkHandle;
static int   parkR = -2;
static int   parkMs;

static void coParker(void* arg)
{
  double t0 = nowSeconds();

  parkR  = corCoLoopPark(&parkHandle, *(int*) arg);
  parkMs = (int) ((nowSeconds() - t0) * 1000);
  done   = 1;
}

static void coWaker(void* arg)
{
  (void) arg;
  corCoLoopWait(-1, 0, 30, NULL);
  corCoLoopWake(parkHandle);
  corCoLoopWake(parkHandle);                                             // twice is once
  COR_CHECK_INT(parkR, -2);                                              // it runs on the loop's next round, not in the call
}


COR_TEST(parkedAndWoken)
{
  int efd     = loopNew();
  int noLimit = -1;

  corCoLoopResume(corCoCreate(coParker, &noLimit));
  corCoLoopResume(corCoCreate(coWaker,  NULL));
  loopRun(efd, &done);

  COR_CHECK_INT(parkR, 1);
  COR_CHECK(parkMs >= 28);
  COR_CHECK(parkHandle == NULL);
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);
}


COR_TEST(parkedAndNotWoken)
{
  int efd = loopNew();
  int ms  = 50;

  corCoLoopResume(corCoCreate(coParker, &ms));
  loopRun(efd, &done);

  COR_CHECK_INT(parkR, 0);
  COR_CHECK(parkMs >= 45);
  COR_CHECK(parkHandle == NULL);
}


COR_TEST(wokenBeforeItsTime)                                             // the deadline goes with the wait
{
  int efd = loopNew();
  int ms  = 5000;

  corCoLoopResume(corCoCreate(coParker, &ms));
  corCoLoopResume(corCoCreate(coWaker,  NULL));
  loopRun(efd, &done);

  COR_CHECK_INT(parkR, 1);
  COR_CHECK(parkMs < 4000);
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);
}


COR_TEST(resumedByAnother)                                               // not by the loop: the wait is over, nothing of it left
{
  int    efd     = loopNew();
  int    ms      = 5000;
  CorCo* coP     = corCoCreate(coParker, &ms);
  CorCo* readerP = corCoCreate(coReader, &ms);

  (void) efd;
  corCoLoopResume(coP);
  corCoLoopResume(coP);
  COR_CHECK_INT(parkR, 0);

  COR_CHECK_INT(pipe(waitPipe), 0);
  corCoLoopResume(readerP);
  corCoLoopResume(readerP);
  COR_CHECK_INT(waitR, 0);
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);
}


COR_TEST(parkOutsideACoroutine)
{
  COR_CHECK_INT(corCoLoopPark(&parkHandle, 10), -1);
}



// -----------------------------------------------------------------------------
//
// corCoLoopCancel - a stopping loop: every waiting coroutine resumed and ended, none waits again
//
static int cancelWait  = -2;                                             // a wait with no limit: -1, ECANCELED
static int cancelErrno;
static int cancelAgain = -2;                                             // a wait after the cancel: -1 at once
static int cancelReady = -2;                                             // ... unless the fd is ready already: 1
static int cancelPark  = -2;                                             // parked with no limit: 0
static int cancelParkAgain = -2;                                         // ... and again: 0, on the loop's next round
static int cancelEnded;

static void coCancelWaiter(void* arg)
{
  (void) arg;
  cancelWait  = corCoLoopWait(waitPipe[0], POLLIN, -1, NULL);
  cancelErrno = errno;
  cancelAgain = corCoLoopWait(waitPipe[0], POLLIN, 5000, NULL);

  (void) !write(waitPipe[1], "x", 1);
  short revents = 0;
  cancelReady = corCoLoopWait(waitPipe[0], POLLIN, 5000, &revents);
  cancelReady = ((revents & POLLIN) != 0) ? cancelReady : -3;
  ++cancelEnded;
}

static void coCancelParker(void* arg)
{
  void* h = NULL;

  (void) arg;
  cancelPark      = corCoLoopPark(&h, -1);
  cancelParkAgain = corCoLoopPark(&h, 5000);
  COR_CHECK(h == NULL);
  ++cancelEnded;
}


COR_TEST(cancelAfterTheWake)                                             // it was woken: that is what it is told
{
  int efd     = loopNew();
  int noLimit = -1;

  corCoLoopResume(corCoCreate(coParker, &noLimit));
  corCoLoopWake(parkHandle);
  corCoLoopCancel();
  loopRun(efd, &done);
  COR_CHECK_INT(parkR, 1);
}


COR_TEST(cancel)
{
  loopNew();
  COR_CHECK_INT(pipe(waitPipe), 0);
  corCoLoopResume(corCoCreate(coCancelWaiter, NULL));                    // both wait with no limit, for nothing that comes
  corCoLoopResume(corCoCreate(coCancelParker, NULL));
  COR_CHECK(corCoLoopPending() == false);

  double t0 = nowSeconds();

  corCoLoopCancel();
  while (corCoLoopPending() == true)
    corCoLoopExpire();

  COR_CHECK_INT(cancelWait, -1);
  COR_CHECK_INT(cancelErrno, ECANCELED);
  COR_CHECK_INT(cancelAgain, -1);
  COR_CHECK_INT(cancelReady, 1);
  COR_CHECK_INT(cancelPark, 0);
  COR_CHECK_INT(cancelParkAgain, 0);
  COR_CHECK_INT(cancelEnded, 2);
  COR_CHECK((nowSeconds() - t0) < 2.0);                                  // not the 5 s of the waits
}


#if defined(__linux__)
static int pollsInterrupted;

static int noEpoll(int efd, int op, int fd, struct epoll_event* evP)
{
  (void) efd; (void) op; (void) fd; (void) evP;
  errno = EPERM;
  return -1;
}

static int noEventfd(unsigned int count, int flags)
{
  (void) count; (void) flags;
  return -1;
}

static int noThread(pthread_t* tP, const pthread_attr_t* attrP, void* (*fn)(void*), void* arg)
{
  (void) tP; (void) attrP; (void) fn; (void) arg;
  return EAGAIN;
}

static int pollInterrupted(struct pollfd* fdV, nfds_t fds, int timeout)  // the first time
{
  if (pollsInterrupted++ == 0)
  {
    errno = EINTR;
    return -1;
  }
  return __real_poll(fdV, fds, timeout);
}

static void coBlockOnce(void* arg)
{
  corCoBlocking(sleep200, arg);
  done = 1;
}


COR_TEST(aSocketTheLoopCannotTake)
{
  int timeout = 1000;

  loopNew();
  COR_CHECK_INT(pipe(waitPipe), 0);
  epoll_ctlMock = noEpoll;
  corCoLoopResume(corCoCreate(coReader, &timeout));
  COR_CHECK_INT(done, 1);                                                // at once
  COR_CHECK_INT(waitR, -1);
  COR_CHECK_INT(corCoLoopTimeoutMs(), -1);
}


COR_TEST(blockingWithoutAThread)                                         // done all the same, on this one
{
  loopNew();

  eventfdMock = noEventfd;
  corCoLoopResume(corCoCreate(coBlockOnce, &blockRan));
  COR_CHECK_INT(blockRan, 1);
  eventfdMock = NULL;

  pthread_createMock = noThread;
  corCoLoopResume(corCoCreate(coBlockOnce, &blockRan));
  COR_CHECK_INT(blockRan, 2);
}


COR_TEST(blockingTheLoopCannotWaitFor)                                   // the thread writes to the coroutine's stack: waited for
{
  loopNew();
  epoll_ctlMock = noEpoll;
  pollMock      = pollInterrupted;
  corCoLoopResume(corCoCreate(coBlockOnce, &blockRan));
  COR_CHECK_INT(done, 1);
  COR_CHECK_INT(blockRan, 1);
  COR_CHECK_INT(pollsInterrupted, 2);
}


COR_TEST(pollInterruptedOutsideACoroutine)
{
  COR_CHECK_INT(pipe(waitPipe), 0);
  pollMock = pollInterrupted;
  COR_CHECK_INT(corCoLoopWait(waitPipe[0], POLLIN, 10, NULL), 0);
  COR_CHECK_INT(pollsInterrupted, 2);
}
#endif
