//
// FILE            corExePathTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <limits.h>                     // PATH_MAX
#include <string.h>                     // strlen, strrchr
#include <unistd.h>                     // access

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corExePath.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



COR_TEST(thisProgram)
{
  char path[PATH_MAX];

  COR_CHECK(corExePath(path, sizeof(path)) == true);
  COR_CHECK(path[0] == '/');
  COR_CHECK_INT(access(path, X_OK), 0);
  COR_CHECK_STR(strrchr(path, '/'), "/corBaseTest");
}


COR_TEST(aBufferTooSmall)
{
  char path[PATH_MAX];
  char small[4];

  COR_CHECK(corExePath(small, sizeof(small)) == false);
  COR_CHECK(corExePath(path, sizeof(path)) == true);

  int len = strlen(path);
  COR_CHECK(corExePath(path, len) == false);                             // no room for the zero
  COR_CHECK(corExePath(path, len + 1) == true);
}


#if defined(__linux__)
static ssize_t noLink(const char* path, char* buf, size_t size)
{
  (void) path; (void) buf; (void) size;
  return -1;
}


COR_TEST(noProc)                                                         // /proc not mounted
{
  char path[PATH_MAX];

  readlinkMock = noLink;
  COR_CHECK(corExePath(path, sizeof(path)) == false);
}
#endif
