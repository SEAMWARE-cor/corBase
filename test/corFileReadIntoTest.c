//
// FILE            corFileReadIntoTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <fcntl.h>                      // open
#include <stdlib.h>                     // mkstemp
#include <unistd.h>                     // write, close, unlink

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corFileReadInto.h"



COR_TEST(readsAndTerminates)
{
  char path[] = "/tmp/corBaseTest.XXXXXX";
  int  fd     = mkstemp(path);
  char buf[16];

  COR_CHECK_INT(write(fd, "hello world", 11), 11);
  close(fd);

  COR_CHECK_INT(corFileReadInto(path, buf, sizeof(buf)), 11);
  COR_CHECK_STR(buf, "hello world");
  COR_CHECK_INT(corFileReadInto(path, buf, 6), 5);                       // what fits, terminated
  COR_CHECK_STR(buf, "hello");
  COR_CHECK_INT(corFileReadInto(path, buf, 1), 0);
  COR_CHECK_STR(buf, "");

  unlink(path);
}


COR_TEST(failures)
{
  char buf[16];

  COR_CHECK_INT(corFileReadInto("/tmp/corBaseTest.not.there", buf, sizeof(buf)), -1);
  COR_CHECK_INT(corFileReadInto("/tmp", buf, sizeof(buf)), -1);          // a directory
  COR_CHECK_INT(corFileReadInto("/dev/null", NULL, 16), -1);
  COR_CHECK_INT(corFileReadInto("/dev/null", buf, 0), -1);
}


#if defined(__linux__)
COR_TEST(aProcFile)                                                      // its size, says stat, is 0
{
  char buf[4096];

  COR_CHECK(corFileReadInto("/proc/self/status", buf, sizeof(buf)) > 100);
}
#endif
