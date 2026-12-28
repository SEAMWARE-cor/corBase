//
// FILE            corMemoryLimitTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <errno.h>                      // errno, ENOENT
#include <stdint.h>                     // uint64_t
#include <string.h>                     // strcmp, strlen, memcpy
#include <unistd.h>                     // pipe, write, close

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corMemoryLimit.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



COR_TEST(noneOrAPlausibleOne)                                            // it depends on where the test runs
{
  uint64_t limit = corMemoryLimit();

  COR_CHECK((limit == 0) || ((limit >= 1024 * 1024) && (limit < (1ULL << 60))));
  COR_CHECK_INT(corMemoryLimit(), limit);
}


#if defined(__linux__)
//
// The files of a cgroup: a path and its content, by pairs
//
static const char* fileV[16];

static int cgroupFile(const char* path, int flags, mode_t mode)
{
  (void) flags; (void) mode;

  for (int ix = 0; fileV[ix] != NULL; ix += 2)
  {
    int fdV[2];

    if (strcmp(fileV[ix], path) != 0)
      continue;

    if ((pipe(fdV) != 0) || (write(fdV[1], fileV[ix + 1], strlen(fileV[ix + 1])) < 0))
      return -1;
    close(fdV[1]);
    return fdV[0];
  }

  errno = ENOENT;
  return -1;
}


COR_TEST(theLowestUpToTheRoot)                                           // cgroup v2
{
  static const char* v[] = { "/proc/self/cgroup",                      "0::/a.slice/b.service\n",
                             "/sys/fs/cgroup/a.slice/b.service/memory.max", "4294967296\n",
                             "/sys/fs/cgroup/a.slice/memory.max",      "1073741824\n",
                             "/sys/fs/cgroup/memory.max",              "2147483648\n" };

  openMock = cgroupFile;
  memcpy(fileV, v, sizeof(v));
  COR_CHECK_INT(corMemoryLimit(), 1073741824);                           // the parent's

  fileV[5] = "max\n";
  COR_CHECK_INT(corMemoryLimit(), 2147483648);                           // the root's: a container sees its own limit there

  fileV[7] = "max\n";
  COR_CHECK_INT(corMemoryLimit(), 4294967296);                           // its own

  fileV[3] = "max\n";
  COR_CHECK_INT(corMemoryLimit(), 0);

  fileV[1] = "0::/\n";                                                   // in a container
  fileV[7] = "536870912\n";
  COR_CHECK_INT(corMemoryLimit(), 536870912);
}


COR_TEST(version1)
{
  openMock = cgroupFile;
  COR_CHECK_INT(corMemoryLimit(), 0);                                    // no cgroup files

  fileV[0] = "/proc/self/cgroup";
  fileV[1] = "12:memory:/docker/1234\n";
  COR_CHECK_INT(corMemoryLimit(), 0);

  fileV[2] = "/sys/fs/cgroup/memory/memory.limit_in_bytes";
  fileV[3] = "268435456\n";
  COR_CHECK_INT(corMemoryLimit(), 268435456);

  fileV[3] = "9223372036854771712\n";                                    // no limit, as v1 says it
  COR_CHECK_INT(corMemoryLimit(), 0);
}
#endif
