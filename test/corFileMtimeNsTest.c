//
// FILE            corFileMtimeNsTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <fcntl.h>                      // AT_FDCWD
#include <stdio.h>                      // fopen
#include <stdlib.h>                     // mkstemp
#include <sys/stat.h>                   // stat, utimensat
#include <unistd.h>                     // unlink, close

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corFileMtimeNs.h"



COR_TEST(nanoseconds)
{
  char            path[] = "/tmp/corBaseTest.XXXXXX";
  int             fd     = mkstemp(path);
  struct timespec tV[2]  = { { 1000, 0 }, { 1700000000, 123456789 } };
  struct stat     st;

  COR_CHECK(fd >= 0);
  COR_CHECK_INT(utimensat(AT_FDCWD, path, tV, 0), 0);
  COR_CHECK_INT(stat(path, &st), 0);
  COR_CHECK_INT(corFileMtimeNs(&st), 1700000000123456789LL);

  close(fd);
  unlink(path);
}
