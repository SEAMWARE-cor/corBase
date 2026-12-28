#ifndef CORBASE_CORUNITTEST_H_
#define CORBASE_CORUNITTEST_H_

//
// FILE            corUnitTest.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// corUnitTest - unit tests of the cor libraries, in C
//
//   COR_TEST(splitsOnTheDelimiter)
//   {
//     COR_CHECK_INT(corStringSplit(s, ',', v, 8), 3);
//     COR_CHECK_STR(v[2], "c");
//   }
//
// One test file per source file: test/<source>Test.c. A COR_TEST registers itself. corUnitTest.c has main():
// a library compiles ../corBase/corUnitTest.c into its test program - it is in no library archive.
//
//   <program> [-l] [-n] [<text>]...    -l: list the tests; -n: all in this process (for gdb);
//                                      <text>: only the tests with it in <file>.<test>
//
// Each test runs in a process of its own: one that crashes, hangs (20 s) or changes the process's state fails alone. A check
// that fails is printed with both values, and the test goes on.
//
#include <stdbool.h>                    // bool



// -----------------------------------------------------------------------------
//
// CorUnitTest - a registered test
//
typedef struct CorUnitTest
{
  const char*          name;
  const char*          file;
  int                  line;
  void               (*func)(void);
  struct CorUnitTest*  next;
} CorUnitTest;



// -----------------------------------------------------------------------------
//
// CorUnitMock - a registered mock
//
typedef struct CorUnitMock
{
  void               (*reset)(void);
  struct CorUnitMock*  next;
} CorUnitMock;



// -----------------------------------------------------------------------------
//
// COR_TEST - a test: its body follows
//
#define COR_TEST(testName)                                                                      \
  static void testName(void);                                                                   \
  __attribute__((constructor)) static void testName ## Register(void)                           \
  {                                                                                             \
    static CorUnitTest test = { #testName, __FILE__, __LINE__, testName, 0 };                   \
    corUnitTestRegister(&test);                                                                 \
  }                                                                                             \
  static void testName(void)



// -----------------------------------------------------------------------------
//
// COR_CHECK* - the checks: a condition; two integers, two strings (NULL allowed): what it is, what it should be
//
#define COR_CHECK(condition)            corUnitTestCheck((condition), #condition, __FILE__, __LINE__)
#define COR_CHECK_INT(value, expected)  corUnitTestCheckInt((long long) (value), (long long) (expected), #value, __FILE__, __LINE__)
#define COR_CHECK_STR(value, expected)  corUnitTestCheckStr((value), (expected), #value, __FILE__, __LINE__)



// -----------------------------------------------------------------------------
//
// COR_MOCK - a function of the system replaced, for the failures that do not come by themselves
//
// The linker does it: with --wrap=malloc, every call to malloc in the test program and in the library's archive goes to
// __wrap_malloc, which this defines - it calls mallocMock, NULL until a test sets it, or else __real_malloc, the system's.
// The library's code is as it is. (Calls inside libc are not seen: strdup's malloc is not mocked.)
//
//   test/mocks.h:    COR_MOCK(void*, malloc, (size_t size), (size))       one line each: the makefile reads the names here
//   test/mocks.c:    #define COR_MOCK_DEFINE
//                    #include "mocks.h"
//   a test:          static void* noMemory(size_t size) { return NULL; }
//                    ...
//                    mallocMock = noMemory;                               until the test sets it to NULL, or ends
//
// Linux only: macOS's linker has no --wrap.
//
#if defined(COR_MOCK_DEFINE)
#define COR_MOCK(type, func, params, args)                                                      \
  extern type __real_ ## func params;                                                           \
  extern type __wrap_ ## func params;                                                           \
  type (*func ## Mock) params = 0;                                                              \
  type __wrap_ ## func params { return (func ## Mock != 0) ? func ## Mock args : __real_ ## func args; }   \
  static void func ## MockReset(void) { func ## Mock = 0; }                                      \
  __attribute__((constructor)) static void func ## MockRegister(void)                           \
  {                                                                                             \
    static CorUnitMock mock = { func ## MockReset, 0 };                                         \
    corUnitTestMockRegister(&mock);                                                             \
  }
#else
#define COR_MOCK(type, func, params, args)                                                      \
  extern type __real_ ## func params;                                                           \
  extern type (*func ## Mock) params;
#endif



extern void corUnitTestRegister(CorUnitTest* testP);
extern void corUnitTestMockRegister(CorUnitMock* mockP);
extern bool corUnitTestCheck(bool ok, const char* what, const char* file, int line);
extern bool corUnitTestCheckInt(long long value, long long expected, const char* what, const char* file, int line);
extern bool corUnitTestCheckStr(const char* value, const char* expected, const char* what, const char* file, int line);

#endif  // CORBASE_CORUNITTEST_H_
