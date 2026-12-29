//
// FILE            corUnitTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdbool.h>                    // bool
#include <stdio.h>                      // printf, fflush
#include <stdlib.h>                     // exit
#include <string.h>                     // strcmp, strrchr, strstr, strsignal
#include <signal.h>                     // SIGALRM
#include <sys/wait.h>                   // waitpid
#include <time.h>                       // clock_gettime
#include <unistd.h>                     // fork, alarm

#include "corBase/corUnitTest.h"        // Own interface



static CorUnitTest* tests    = NULL;    // in order of file and line
static CorUnitMock* mocks    = NULL;
static int          checks   = 0;       // of this process
static int          failures = 0;



// -----------------------------------------------------------------------------
//
// baseName - the file of a path
//
static const char* baseName(const char* path)
{
  const char* slash = strrchr(path, '/');

  return (slash != NULL) ? &slash[1] : path;
}



// -----------------------------------------------------------------------------
//
// corUnitTestRegister - before main(), from COR_TEST
//
void corUnitTestRegister(CorUnitTest* testP)
{
  CorUnitTest** pP = &tests;

  while (*pP != NULL)
  {
    int c = strcmp((*pP)->file, testP->file);

    if ((c > 0) || ((c == 0) && ((*pP)->line > testP->line)))
      break;
    pP = &(*pP)->next;
  }

  testP->next = *pP;
  *pP         = testP;
}



// -----------------------------------------------------------------------------
//
// corUnitTestMockRegister - before main(), from COR_MOCK
//
void corUnitTestMockRegister(CorUnitMock* mockP)
{
  mockP->next = mocks;
  mocks       = mockP;
}



// -----------------------------------------------------------------------------
//
// mocksReset - the system's own functions again, after a test: gcov and the sanitizers write their files at exit
//
static void mocksReset(void)
{
  for (CorUnitMock* mockP = mocks; mockP != NULL; mockP = mockP->next)
    mockP->reset();
}



// -----------------------------------------------------------------------------
//
// corUnitTestCheck -
//
bool corUnitTestCheck(bool ok, const char* what, const char* file, int line)
{
  ++checks;

  if (ok == false)
  {
    ++failures;
    printf("  %s:%d: not true: %s\n", baseName(file), line, what);
  }

  return ok;
}



// -----------------------------------------------------------------------------
//
// corUnitTestCheckInt -
//
bool corUnitTestCheckInt(long long value, long long expected, const char* what, const char* file, int line)
{
  ++checks;

  if (value != expected)
  {
    ++failures;
    printf("  %s:%d: %s is %lld, not %lld\n", baseName(file), line, what, value, expected);
  }

  return value == expected;
}



// -----------------------------------------------------------------------------
//
// corUnitTestCheckStr -
//
bool corUnitTestCheckStr(const char* value, const char* expected, const char* what, const char* file, int line)
{
  bool ok = ((value == NULL) || (expected == NULL)) ? (value == expected) : (strcmp(value, expected) == 0);

  ++checks;

  if (ok == false)
  {
    ++failures;
    printf("  %s:%d: %s is %s%s%s, not %s%s%s\n", baseName(file), line, what,
           (value    != NULL) ? "\"" : "", (value    != NULL) ? value    : "NULL", (value    != NULL) ? "\"" : "",
           (expected != NULL) ? "\"" : "", (expected != NULL) ? expected : "NULL", (expected != NULL) ? "\"" : "");
  }

  return ok;
}



// -----------------------------------------------------------------------------
//
// testRun - true if the test passed: no check failed, there was one, and the process ended by itself
//
// COR_UNIT_TEST_ALARM - seconds a test may run before it is taken for hung and killed. The sanitizer build
// instruments every memory access and runs several times slower, so a thorough test that fits in 20 s plain
// needs more there (and more again on a slow arm runner); the cap only exists to catch a real hang, so it is
// raised under the sanitizer rather than letting a legitimate test trip it. A build may override it with -D.
//
#ifndef COR_UNIT_TEST_ALARM
#  if defined(__SANITIZE_ADDRESS__)              // gcc, and clang's -fsanitize=address
#    define COR_UNIT_TEST_ALARM 120
#  elif defined(__has_feature)                   // clang; its __has_feature is only safe to call once defined
#    if __has_feature(address_sanitizer)
#      define COR_UNIT_TEST_ALARM 120
#    else
#      define COR_UNIT_TEST_ALARM 20
#    endif
#  else
#    define COR_UNIT_TEST_ALARM 20
#  endif
#endif

static bool testRun(CorUnitTest* testP, bool ownProcess)
{
  int status = 0;

  if (ownProcess == true)
  {
    fflush(NULL);                                     // else the child writes our buffers again

    pid_t pid = fork();

    if (pid == 0)
    {
      alarm(COR_UNIT_TEST_ALARM);
      testP->func();
      mocksReset();
      if (checks == 0)
        printf("  no check was made\n");
      exit(((failures == 0) && (checks > 0)) ? 0 : 1);  // exit, not _exit: gcov, the sanitizers and valgrind report at exit
    }

    if ((pid < 0) || (waitpid(pid, &status, 0) != pid))
    {
      printf("  no process for the test\n");
      return false;
    }

    if (WIFSIGNALED(status))
    {
      if (WTERMSIG(status) == SIGALRM)
        printf("  not done after %d s\n", COR_UNIT_TEST_ALARM);
      else
        printf("  killed by signal %d (%s)\n", WTERMSIG(status), strsignal(WTERMSIG(status)));
    }

    return WIFEXITED(status) && (WEXITSTATUS(status) == 0);
  }

  int checksBefore   = checks;
  int failuresBefore = failures;

  testP->func();
  mocksReset();
  return (failures == failuresBefore) && (checks > checksBefore);
}



// -----------------------------------------------------------------------------
//
// main -
//
int main(int argC, char* argV[])
{
  bool  list       = false;
  bool  ownProcess = true;
  int   texts      = 0;                               // argV[1..texts]: the texts, moved to the front
  int   run        = 0;
  int   failed     = 0;

  for (int ix = 1; ix < argC; ix++)
  {
    if      (strcmp(argV[ix], "-l") == 0) list       = true;
    else if (strcmp(argV[ix], "-n") == 0) ownProcess = false;
    else if (argV[ix][0] == '-')
    {
      fprintf(stderr, "usage: %s [-l (list)] [-n (all in one process)] [<text>]...\n", argV[0]);
      return 2;
    }
    else
      argV[++texts] = argV[ix];
  }

  for (CorUnitTest* testP = tests; testP != NULL; testP = testP->next)
  {
    char        name[256];
    const char* file  = baseName(testP->file);
    const char* dot   = strrchr(file, '.');
    bool        wanted = (texts == 0);

    snprintf(name, sizeof(name), "%.*s.%s", (dot != NULL) ? (int) (dot - file) : (int) strlen(file), file, testP->name);

    for (int ix = 1; ix <= texts; ix++)
      wanted = wanted || (strstr(name, argV[ix]) != NULL);

    if (wanted == false)
      continue;

    ++run;

    if (list == true)
    {
      printf("%s\n", name);
      continue;
    }

    struct timespec t0;
    struct timespec t1;

    clock_gettime(CLOCK_MONOTONIC, &t0);
    bool ok = testRun(testP, ownProcess);
    clock_gettime(CLOCK_MONOTONIC, &t1);

    printf("%s  %s (%ld ms)\n", (ok == true) ? "ok  " : "FAIL", name, (long) ((t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000));

    if (ok == false)
      ++failed;
  }

  if (list == true)
    return 0;

  if (run == 0)
    printf("no test to run\n");
  else
    printf("%d tests, %d failed\n", run, failed);

  return ((run > 0) && (failed == 0)) ? 0 : 1;
}
