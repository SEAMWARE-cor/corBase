//
// FILE            corCpuCountTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                     // sched_setaffinity, CPU_SET
#endif
#include <sched.h>                      // sched_setaffinity
#include <stdio.h>                      // fmemopen
#include <string.h>                     // strcmp, strlen
#include <unistd.h>                     // sysconf

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corCpuCount.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



COR_TEST(atLeastOneAtMostTheMachines)
{
  COR_CHECK(corCpuCount() >= 1);
  COR_CHECK(corCpuCount() <= sysconf(_SC_NPROCESSORS_CONF));
}


#if defined(__linux__)
COR_TEST(followsTheAffinityMask)
{
  cpu_set_t all;
  cpu_set_t one;

  COR_CHECK_INT(sched_getaffinity(0, sizeof(all), &all), 0);

  int cpu = 0;
  while (CPU_ISSET(cpu, &all) == 0)
    ++cpu;

  CPU_ZERO(&one);
  CPU_SET(cpu, &one);
  COR_CHECK_INT(sched_setaffinity(0, sizeof(one), &one), 0);             // as taskset, for this test's process
  COR_CHECK_INT(corCpuCount(), 1);
}
#endif


#if defined(__linux__)
static const char* maxV2;                                                // cgroup v2's cpu.max
static const char* quotaV1;                                              // v1's two files
static const char* periodV1;
static int         cpus = 8;

static FILE* cgroupFile(const char* path, const char* mode)
{
  const char* s = (strcmp(path, "/sys/fs/cgroup/cpu.max")               == 0) ? maxV2   :
                  (strcmp(path, "/sys/fs/cgroup/cpu/cpu.cfs_quota_us")  == 0) ? quotaV1 :
                  (strcmp(path, "/sys/fs/cgroup/cpu/cpu.cfs_period_us") == 0) ? periodV1 : NULL;

  return (s != NULL) ? fmemopen((void*) s, strlen(s), mode) : NULL;
}

static int affinity(pid_t pid, size_t size, cpu_set_t* setP)
{
  (void) pid; (void) size;
  if (cpus == 0)
    return -1;

  CPU_ZERO(setP);
  for (int cpu = 0; cpu < cpus; cpu++)
    CPU_SET(cpu, setP);
  return 0;
}

static long online(int name)
{
  (void) name;
  return 3;
}

static long unknown(int name)
{
  (void) name;
  return -1;
}


COR_TEST(theContainersQuota)
{
  fopenMock             = cgroupFile;
  sched_getaffinityMock = affinity;

  COR_CHECK_INT(corCpuCount(), 8);                                       // no cgroup files at all

  maxV2 = "max 100000\n";     COR_CHECK_INT(corCpuCount(), 8);
  maxV2 = "200000 100000\n";  COR_CHECK_INT(corCpuCount(), 2);           // docker --cpus 2
  maxV2 = "150000 100000\n";  COR_CHECK_INT(corCpuCount(), 2);           // --cpus 1.5: rounded up
  maxV2 = "10000 100000\n";   COR_CHECK_INT(corCpuCount(), 1);
  maxV2 = "1600000 100000\n"; COR_CHECK_INT(corCpuCount(), 8);           // more than there are
  maxV2 = "garbage\n";        COR_CHECK_INT(corCpuCount(), 8);

  maxV2 = NULL;
  quotaV1 = "-1\n";     periodV1 = "100000\n"; COR_CHECK_INT(corCpuCount(), 8);
  quotaV1 = "250000\n";                        COR_CHECK_INT(corCpuCount(), 3);
  periodV1 = "x\n";                            COR_CHECK_INT(corCpuCount(), 8);
  periodV1 = NULL;                             COR_CHECK_INT(corCpuCount(), 8);
  quotaV1 = "x\n";                             COR_CHECK_INT(corCpuCount(), 8);
}


COR_TEST(noAffinityMask)
{
  fopenMock             = cgroupFile;
  sched_getaffinityMock = affinity;
  cpus                  = 0;

  sysconfMock = online;
  COR_CHECK_INT(corCpuCount(), 3);
  sysconfMock = unknown;
  COR_CHECK_INT(corCpuCount(), 1);
}
#endif
