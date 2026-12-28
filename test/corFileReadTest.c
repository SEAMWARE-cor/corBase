//
// FILE            corFileReadTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <errno.h>                      // errno, EACCES
#include <stdio.h>                      // snprintf
#include <stdlib.h>                     // mkdtemp, free
#include <string.h>                     // memcmp, memset
#include <unistd.h>                     // unlink, rmdir

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corFileRead.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



static void fileMake(char* dir, const char* content, int len)
{
  char path[64];

  strcpy(dir, "/tmp/corBaseTest.XXXXXX");
  COR_CHECK(mkdtemp(dir) != NULL);
  snprintf(path, sizeof(path), "%s/f", dir);

  FILE* fP = fopen(path, "w");
  COR_CHECK((fP != NULL) && (fwrite(content, 1, len, fP) == (size_t) len) && (fclose(fP) == 0));
}

static void fileRemove(const char* dir)
{
  char path[64];

  snprintf(path, sizeof(path), "%s/f", dir);
  unlink(path);
  rmdir(dir);
}


COR_TEST(readsTheWholeFile)
{
  char  dir[32];
  char* buf = NULL;
  int   len = -1;

  fileMake(dir, "one\0two", 7);                                          // a zero byte is a byte
  COR_CHECK_INT(corFileRead(dir, (char*) "f", &buf, &len), 0);
  COR_CHECK_INT(len, 7);
  COR_CHECK((buf != NULL) && (memcmp(buf, "one\0two", 8) == 0));         // 8: zero-terminated

  free(buf);
  fileRemove(dir);
}


COR_TEST(anEmptyFile)
{
  char  dir[32];
  char* buf = NULL;
  int   len = -1;

  fileMake(dir, "", 0);
  COR_CHECK_INT(corFileRead(dir, (char*) "f", &buf, &len), 0);
  COR_CHECK_INT(len, 0);
  COR_CHECK_STR(buf, "");

  free(buf);
  fileRemove(dir);
}


COR_TEST(noFile)
{
  char* buf = NULL;
  int   len = -1;

  COR_CHECK_INT(corFileRead((char*) "/tmp", (char*) "corBaseTest.not.there", &buf, &len), 1);
  COR_CHECK_INT(corFileRead((char*) "/", (char*) "tmp", &buf, &len), 3);  // a directory opens, and cannot be read
  COR_CHECK(buf == NULL);
  COR_CHECK_INT(len, -1);
}


COR_TEST(aPathThatDoesNotFit)                                            // cut, it would name another file
{
  char  name[2000];
  char* buf = NULL;
  int   len = -1;

  memset(name, '/', sizeof(name) - 1);                                   // cut to 1023 slashes: "/", which exists
  name[sizeof(name) - 1] = 0;
  COR_CHECK_INT(corFileRead((char*) "", name, &buf, &len), 1);
}


#if defined(__linux__)
static void* noMemory(size_t size)
{
  (void) size;
  return NULL;
}

static int noOpen(const char* path, int flags, mode_t mode)
{
  (void) path; (void) flags; (void) mode;
  errno = EACCES;
  return -1;
}

static int statTooBig(const char* path, struct stat* statP)              // the file was cut after it
{
  int r = __real_stat(path, statP);

  statP->st_size += 10;
  return r;
}


COR_TEST(failures)
{
  char  dir[32];
  char* buf = NULL;
  int   len = -1;

  fileMake(dir, "content", 7);

  openMock = noOpen;
  COR_CHECK_INT(corFileRead(dir, (char*) "f", &buf, &len), 1);
  openMock = NULL;

  mallocMock = noMemory;
  COR_CHECK_INT(corFileRead(dir, (char*) "f", &buf, &len), 2);
  mallocMock = NULL;

  statMock = statTooBig;
  COR_CHECK_INT(corFileRead(dir, (char*) "f", &buf, &len), 4);
  statMock = NULL;

  COR_CHECK(buf == NULL);
  COR_CHECK_INT(len, -1);
  fileRemove(dir);
}
#endif
