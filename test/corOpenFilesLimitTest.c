//
// FILE            corOpenFilesLimitTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <limits.h>                     // INT_MAX
#include <sys/resource.h>               // getrlimit, setrlimit

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corOpenFilesLimit.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



//
// Every test runs in a process of its own: what it does to the limit stays there. (The hard limit is left alone:
// valgrind does not let it be changed.)
//
static void softSet(rlim_t soft)
{
  struct rlimit limit;

  getrlimit(RLIMIT_NOFILE, &limit);
  limit.rlim_cur = soft;
  COR_CHECK_INT(setrlimit(RLIMIT_NOFILE, &limit), 0);
}

static int soft(void)
{
  struct rlimit limit;

  getrlimit(RLIMIT_NOFILE, &limit);
  return (int) limit.rlim_cur;
}


COR_TEST(raisedToWhatIsWanted)
{
  softSet(100);
  COR_CHECK_INT(corOpenFilesLimit(300), 300);
  COR_CHECK_INT(soft(), 300);
}


COR_TEST(neverLowered)
{
  softSet(300);
  COR_CHECK_INT(corOpenFilesLimit(200), 300);
  COR_CHECK_INT(soft(), 300);
}


#if defined(__linux__)
static rlim_t given[2];

static int limits(int resource, struct rlimit* limitP)
{
  (void) resource;
  limitP->rlim_cur = given[0];
  limitP->rlim_max = given[1];
  return 0;
}

static int noLimits(int resource, struct rlimit* limitP)
{
  (void) resource;
  (void) limitP;
  return -1;
}

static int refused(int resource, const struct rlimit* limitP)
{
  (void) resource;
  (void) limitP;
  return -1;
}


static int taken(int resource, const struct rlimit* limitP)
{
  (void) resource;
  given[0] = limitP->rlim_cur;
  return 0;
}


COR_TEST(theHardLimitIsTheMost)
{
  getrlimitMock = limits;
  setrlimitMock = taken;

  given[0] = 100;
  given[1] = 400;
  COR_CHECK_INT(corOpenFilesLimit(5000), 400);
  COR_CHECK_INT(given[0], 400);
}


COR_TEST(withoutLimits)
{
  getrlimitMock = limits;
  setrlimitMock = refused;

  given[0] = given[1] = RLIM_INFINITY;
  COR_CHECK_INT(corOpenFilesLimit(1000), INT_MAX);

  given[0] = 10;                                                         // to be raised, and it is refused
  COR_CHECK_INT(corOpenFilesLimit(1000), 10);
}


COR_TEST(unknown)
{
  getrlimitMock = noLimits;
  COR_CHECK_INT(corOpenFilesLimit(1000), -1);
}
#endif
