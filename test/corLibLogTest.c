//
// FILE            corLibLogTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdarg.h>                     // va_list
#include <stdio.h>                      // vsnprintf
#include <stdlib.h>                     // mkstemp
#include <string.h>                     // strstr
#include <sys/wait.h>                   // waitpid
#include <unistd.h>                     // dup2, fork

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corBaseInit.h"
#include "corBase/corLibLog.h"



// -----------------------------------------------------------------------------
//
// ownerLog - what an executable passes to corBaseInit (corLogOut's signature)
//
static char ownerType;
static int  ownerAux;
static char ownerMsg[256];
static char ownerFunction[64];

static void ownerLog(const char* fileName, int lineNo, const char* functionName, char type, int aux, const char* format, ...)
{
  va_list ap;

  (void) fileName;
  (void) lineNo;

  ownerType = type;
  ownerAux  = aux;
  snprintf(ownerFunction, sizeof(ownerFunction), "%s", functionName);

  va_start(ap, format);
  vsnprintf(ownerMsg, sizeof(ownerMsg), format, ap);
  va_end(ap);
}


COR_TEST(theOwnerGetsTheLines)
{
  corBaseInit(ownerLog);

  COR_LIB_W("warning %d", 7);
  COR_CHECK_INT(ownerType, 'W');
  COR_CHECK_INT(ownerAux, -1);
  COR_CHECK_STR(ownerMsg, "warning 7");
  COR_CHECK_STR(ownerFunction, "theOwnerGetsTheLines");

  COR_LIB_E("error"); COR_CHECK_INT(ownerType, 'E');
  COR_LIB_I("info");  COR_CHECK_INT(ownerType, 'I');
  COR_LIB_V("verb");  COR_CHECK_INT(ownerType, 'V');
}


static int returnsInt(void)   { COR_LIB_RE(42, "returning %d", 42); }
static void returnsVoid(void) { COR_LIB_RVE("returning"); }

COR_TEST(theReturningMacros)
{
  corBaseInit(ownerLog);

  COR_CHECK_INT(returnsInt(), 42);
  COR_CHECK_INT(ownerType, 'E');
  COR_CHECK_STR(ownerMsg, "returning 42");

  returnsVoid();
  COR_CHECK_STR(ownerMsg, "returning");

  int   status = 0;
  pid_t pid    = fork();

  if (pid == 0)
    COR_LIB_X(3, "exit");
  waitpid(pid, &status, 0);
  COR_CHECK(WIFEXITED(status) && (WEXITSTATUS(status) == 3));
}


COR_TEST(traces)
{
  corBaseInit(ownerLog);
  COR_LIB_T(301, "trace %s", "line");

#ifdef COR_T_ON
  unsigned int levelV[16] = { 0 };                                       // without the levels, every trace goes to the owner

  COR_CHECK_INT(ownerType, 'T');
  COR_CHECK_INT(ownerAux, 301);
  COR_CHECK_STR(ownerMsg, "trace line");

  corBaseTraceLevelsSet(levelV, 16);
  ownerType = 0;
  COR_LIB_T(301, "off");
  COR_CHECK_INT(ownerType, 0);

  levelV[301 / 32] |= 1u << (301 % 32);                                  // read in place: seen at once
  COR_LIB_T(301, "on");
  COR_CHECK_STR(ownerMsg, "on");

  ownerType = 0;
  COR_LIB_T(300, "its neighbour");
  COR_LIB_T(5000, "past the levels");
  COR_CHECK_INT(ownerType, 0);
#else
  COR_CHECK_INT(ownerType, 0);                                           // not a debug build: compiled out
#endif
}


COR_TEST(withoutAnOwner)                                                 // errors to stderr, the rest dropped
{
  char path[]    = "/tmp/corBaseTest.XXXXXX";
  int  fd        = mkstemp(path);
  int  stderrFd  = dup(2);
  char text[512] = { 0 };

  dup2(fd, 2);
  COR_LIB_I("an info line");
  COR_LIB_T(300, "a trace line");
  COR_LIB_E("the error %d", 1);
  COR_LIB_W("the warning");
  dup2(stderrFd, 2);

  COR_CHECK(pread(fd, text, sizeof(text) - 1, 0) > 0);
  COR_CHECK(strncmp(text, "E: corLibLogTest.c[", 19) == 0);              // the file without its directory
  COR_CHECK(strstr(text, "]: withoutAnOwner: the error 1\nW: ") != NULL);
  COR_CHECK(strstr(text, "the warning\n") != NULL);
  COR_CHECK((strstr(text, "info") == NULL) && (strstr(text, "trace") == NULL));

  close(fd);
  unlink(path);
}
