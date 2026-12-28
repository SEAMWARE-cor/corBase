//
// FILE            CorErrorStackTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdio.h>                      // freopen, fflush
#include <stdlib.h>                     // mkstemp
#include <string.h>                     // strstr
#include <unistd.h>                     // dup2, unlink

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/CorErrorStack.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



COR_TEST(pushAndGrow)
{
  CorErrorStack es;

  corErrorInit(&es, 2);
  for (int ix = 0; ix < 20; ix++)                                        // more than it was made for
    corErrorPush(&es, ix, "title", "where", "detail");

  COR_CHECK_INT(es.ix, 20);
  COR_CHECK(es.errorSize >= 20);
  COR_CHECK_INT(es.errorV[0].code, 0);
  COR_CHECK_INT(es.errorV[19].code, 19);
  COR_CHECK_STR(es.errorV[19].title, "title");
  COR_CHECK_STR(es.errorV[19].where, "where");
  COR_CHECK_STR(es.errorV[19].detail, "detail");
  COR_CHECK_STR(es.errorV[19].function, "pushAndGrow");
  COR_CHECK(es.errorV[19].line > 0);

  corErrorFree(&es);
  COR_CHECK(es.errorV == NULL);
  corErrorFree(&es);                                                     // twice is once
}


COR_TEST(flush)
{
  CorErrorStack es;
  char          path[]    = "/tmp/corBaseTest.XXXXXX";
  int           fd        = mkstemp(path);
  int           stdoutFd  = dup(1);
  char          text[512] = { 0 };

  corErrorInit(&es, 2);
  fflush(stdout);
  dup2(fd, 1);
  corErrorFlushToScreen(&es);                                            // empty: nothing
  corErrorPush(&es, 7, "no such file", "config", "a.json");
  corErrorPush(&es, 8, "give up", "main", "bye");
  corErrorFlushToScreen(&es);
  fflush(stdout);
  dup2(stdoutFd, 1);

  COR_CHECK(pread(fd, text, sizeof(text) - 1, 0) > 0);
  COR_CHECK(strncmp(text, "Error 1: 0007: ", 15) == 0);
  COR_CHECK(strstr(text, ":flush: no such file|config|: a.json\nError 1: 0008: ") != NULL);
  COR_CHECK(strstr(text, ":flush: give up|main|: bye\n") != NULL);
  COR_CHECK_INT(es.ix, 0);
  COR_CHECK_INT(es.errorCounter, 1);

  corErrorFree(&es);
  close(fd);
  unlink(path);
}


#if defined(__linux__)
static void* noRealloc(void* p, size_t size)
{
  (void) p; (void) size;
  return NULL;
}


COR_TEST(noMemoryToGrow)                                                 // the error is lost, those before it are not
{
  CorErrorStack es;

  corErrorInit(&es, 1);
  corErrorPush(&es, 1, "one", "where", "detail");
  reallocMock = noRealloc;
  corErrorPush(&es, 2, "two", "where", "detail");
  reallocMock = NULL;

  COR_CHECK_INT(es.ix, 1);
  COR_CHECK_STR(es.errorV[0].title, "one");

  corErrorPush(&es, 3, "three", "where", "detail");
  COR_CHECK_INT(es.ix, 2);
  COR_CHECK_STR(es.errorV[1].title, "three");
  corErrorFree(&es);
}
#endif
