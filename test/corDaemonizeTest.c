//
// FILE            corDaemonizeTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <setjmp.h>                     // setjmp, longjmp
#include <stdlib.h>                     // exit
#include <string.h>                     // strcmp
#include <sys/stat.h>                   // fstat, stat
#include <sys/wait.h>                   // waitpid
#include <unistd.h>                     // fork, pipe, getsid, getcwd

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corDaemonize.h"

#if defined(__linux__)
#include "mocks.h"                      // the system's failures
#endif



//
// A child calls corDaemonize: it - the daemon's parent - exits 0 at once, and the daemon reports over a pipe
//
COR_TEST(theDaemon)
{
  int fdV[2];
  int status = -1;

  COR_CHECK_INT(pipe(fdV), 0);

  pid_t child = fork();

  if (child == 0)
  {
    close(fdV[0]);
    if (corDaemonize() != 0)
      exit(2);

    char        cwd[8]    = { 0 };
    char        report[4] = { 0 };
    struct stat null;

    stat("/dev/null", &null);
    report[0] = (getsid(0) == getpid()) ? 's' : '-';
    report[1] = ((getcwd(cwd, sizeof(cwd)) != NULL) && (strcmp(cwd, "/") == 0)) ? 'c' : '-';
    report[2] = 'n';

    for (int fd = 0; fd <= 2; fd++)
    {
      struct stat st;

      if ((fstat(fd, &st) != 0) || (st.st_rdev != null.st_rdev))
        report[2] = '-';
    }

    exit((write(fdV[1], report, 3) == 3) ? 0 : 3);
  }

  close(fdV[1]);
  waitpid(child, &status, 0);
  COR_CHECK(WIFEXITED(status) && (WEXITSTATUS(status) == 0));

  char report[4] = { 0 };

  COR_CHECK_INT(read(fdV[0], report, 3), 3);                             // EOF only when the daemon has written or ended
  COR_CHECK_STR(report, "scn");                                          // a session of its own, cwd /, 0-2 on /dev/null
}


#if defined(__linux__)
static pid_t   forkResult;
static int     exitCode = -1;
static jmp_buf exitJump;
static int     dupsLeft;

static pid_t forkAs(void)                    { return forkResult; }
static pid_t noSession(void)                 { return -1; }
static int   noChdir(const char* path)       { (void) path; return -1; }
static int   noOpen(const char* path, int flags, mode_t mode) { (void) path; (void) flags; (void) mode; return -1; }
static int   dupsThenNone(int fd, int fd2)   { (void) fd; return (dupsLeft-- > 0) ? fd2 : -1; }

static void exitInstead(int code)
{
  exitCode = code;
  longjmp(exitJump, 1);
}


COR_TEST(theParentExits)                                                 // with 0, by _exit
{
  forkMock   = forkAs;
  forkResult = 1234;
  _exitMock  = exitInstead;

  if (setjmp(exitJump) == 0)
    corDaemonize();
  COR_CHECK_INT(exitCode, 0);
}


//
// asDaemon - corDaemonize's second half, in the test's own process: fork and setsid say that it went well
//
static void asDaemon(void)
{
  forkMock   = forkAs;
  forkResult = 0;
  setsidMock = forkAs;
}


COR_TEST(noFork)      { asDaemon(); forkResult = -1;         COR_CHECK_INT(corDaemonize(), -1); }
COR_TEST(noSetsid)    { asDaemon(); setsidMock = noSession;  COR_CHECK_INT(corDaemonize(), -1); }
COR_TEST(noRoot)      { asDaemon(); chdirMock  = noChdir;    COR_CHECK_INT(corDaemonize(), -1); }
COR_TEST(noDevNull)   { asDaemon(); openMock   = noOpen;     COR_CHECK_INT(corDaemonize(), -1); }


COR_TEST(noDup2)                                                         // the first, the second or the third
{
  asDaemon();
  dup2Mock = dupsThenNone;

  for (int dups = 0; dups <= 3; dups++)
  {
    dupsLeft = dups;
    COR_CHECK_INT(corDaemonize(), (dups == 3) ? 0 : -1);
  }
}
#endif
