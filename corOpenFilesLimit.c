//
// FILE            corOpenFilesLimit.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <limits.h>                                   // INT_MAX, OPEN_MAX
#include <sys/resource.h>                             // getrlimit, setrlimit, RLIMIT_NOFILE

#include "corBase/corOpenFilesLimit.h"                // Own interface



// -----------------------------------------------------------------------------
//
// corOpenFilesLimit -
//
// The soft limit is what a process gets when nobody thought of it - 1024 in a shell and in a container of a docker
// daemon without a default of its own; the hard limit is what it may have, and a server that has a connection per
// client asks for it. (The soft one is low for the sake of programs that use select().)
//
int corOpenFilesLimit(int wanted)
{
  struct rlimit limit;

  if (getrlimit(RLIMIT_NOFILE, &limit) != 0)
    return -1;

  rlim_t now  = limit.rlim_cur;
  rlim_t goal = ((limit.rlim_max == RLIM_INFINITY) || (limit.rlim_max > (rlim_t) wanted)) ? (rlim_t) wanted : limit.rlim_max;

#ifdef __APPLE__
  if (goal > OPEN_MAX)                                // more is refused there, whatever the hard limit says
    goal = OPEN_MAX;
#endif

  if ((now != RLIM_INFINITY) && (now < goal))
  {
    limit.rlim_cur = goal;
    if (setrlimit(RLIMIT_NOFILE, &limit) == 0)
      now = goal;
  }

  return ((now == RLIM_INFINITY) || (now > INT_MAX)) ? INT_MAX : (int) now;
}
