//
// FILE            corMemory.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2027 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <errno.h>                                    // errno, ENOMEM
#include <pthread.h>                                  // pthread_mutex_*
#include <stdatomic.h>                                // atomic_*
#include <stdbool.h>                                  // bool
#include <stddef.h>                                   // size_t
#include <stdint.h>                                   // int64_t
#include <stdlib.h>                                   // malloc, calloc, realloc
#include <string.h>                                   // strlen, memcpy
#include <time.h>                                     // clock_gettime, nanosleep

#include "corBase/corLibLog.h"                        // COR_LIB_W
#include "corBase/corMemory.h"                        // Own interface



// -----------------------------------------------------------------------------
//
// State - set once by corMemoryWaitSet, but for the number of threads that wait
//
atomic_int              corMemoryWaiting = 0;

static int              waitMs           = 0;
static size_t           hugeSize         = 0;
static void           (*giveUpF)(size_t size, int waitedMs) = NULL;
static atomic_bool      said             = false;     // this shortage is in the log
static pthread_mutex_t  giveUpMutex      = PTHREAD_MUTEX_INITIALIZER;



// -----------------------------------------------------------------------------
//
// corMemoryWaitSet -
//
void corMemoryWaitSet(int maxMs, size_t huge, void (*giveUp)(size_t size, int waitedMs))
{
  waitMs   = maxMs;
  hugeSize = huge;
  giveUpF  = giveUp;
}



// -----------------------------------------------------------------------------
//
// nowMs -
//
static int64_t nowMs(void)
{
  struct timespec ts;

  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (int64_t) ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}



// -----------------------------------------------------------------------------
//
// again - the allocation that failed, tried until there is memory or the time is up
//
// The log takes no memory for a line this short, so it can be written here. Once per shortage, and not for one that is
// over within 100 ms.
//
static void* again(void* oldP, size_t size, bool zero)
{
  if ((waitMs <= 0) || (size > hugeSize))
    return NULL;

  struct timespec pause  = { 0, 10 * 1000 * 1000 };
  int64_t         start  = nowMs();
  int             waited = 0;
  void*           p      = NULL;

  atomic_fetch_add(&corMemoryWaiting, 1);

  while ((p == NULL) && (waited < waitMs))
  {
    nanosleep(&pause, NULL);

    p      = (zero == true) ? calloc(1, size) : realloc(oldP, size);      // realloc(NULL, size) is malloc(size)
    waited = (int) (nowMs() - start);

    if ((p == NULL) && (waited >= 100) && (atomic_exchange(&said, true) == false))
      COR_LIB_W("out of memory (an allocation of %zu bytes) - waiting for up to %d ms for some to be freed", size, waitMs);
  }

  if (p == NULL)
  {
    pthread_mutex_lock(&giveUpMutex);
    if (giveUpF != NULL)
      giveUpF(size, waited);
    pthread_mutex_unlock(&giveUpMutex);
  }

  if ((atomic_fetch_sub(&corMemoryWaiting, 1) == 1) && (atomic_exchange(&said, false) == true) && (p != NULL))
    COR_LIB_W("there is memory again, after %d ms", waited);

  if (p == NULL)
    errno = ENOMEM;

  return p;
}



// -----------------------------------------------------------------------------
//
// corMalloc -
//
void* corMalloc(size_t size)
{
  void* p = malloc(size);

  return ((p != NULL) || (size == 0)) ? p : again(NULL, size, false);
}



// -----------------------------------------------------------------------------
//
// corCalloc -
//
void* corCalloc(size_t items, size_t size)
{
  size_t total;

  if (__builtin_mul_overflow(items, size, &total) == true)
  {
    errno = ENOMEM;
    return NULL;
  }

  void* p = calloc(items, size);

  return ((p != NULL) || (total == 0)) ? p : again(NULL, total, true);
}



// -----------------------------------------------------------------------------
//
// corRealloc - as realloc: what was there is still there when it returns NULL
//
void* corRealloc(void* oldP, size_t size)
{
  void* p = realloc(oldP, size);

  return ((p != NULL) || (size == 0)) ? p : again(oldP, size, false);
}



// -----------------------------------------------------------------------------
//
// corStrdup -
//
char* corStrdup(const char* s)
{
  size_t size = strlen(s) + 1;
  char*  p    = (char*) corMalloc(size);

  if (p != NULL)
    memcpy(p, s, size);

  return p;
}
