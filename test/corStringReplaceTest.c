//
// FILE            corStringReplaceTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                     // memset

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStringReplace.h"



COR_TEST(everyOccurrence)
{
  char out[32];

  COR_CHECK_STR(corStringReplace("a-b-c", "-", "+", out, sizeof(out)), "a+b+c");
  COR_CHECK_STR(corStringReplace("a-b-c", "-", " and ", out, sizeof(out)), "a and b and c");
  COR_CHECK_STR(corStringReplace("a-b-c", "-", "", out, sizeof(out)), "abc");
  COR_CHECK_STR(corStringReplace("aaa", "aa", "b", out, sizeof(out)), "ba");    // left to right
  COR_CHECK_STR(corStringReplace("aa", "a", "aa", out, sizeof(out)), "aaaa");   // what is put in is not looked at
  COR_CHECK_STR(corStringReplace("abc", "x", "y", out, sizeof(out)), "abc");
  COR_CHECK_STR(corStringReplace("", "x", "y", out, sizeof(out)), "");
}


COR_TEST(nothingToReplace)                                               // an empty string is everywhere: left alone
{
  char out[32];

  COR_CHECK_STR(corStringReplace("abc", "", "x", out, sizeof(out)), "abc");
  COR_CHECK_STR(corStringReplace("abc", "", "", out, sizeof(out)), "abc");
}


COR_TEST(neverPastTheBuffer)
{
  char out[8];

  memset(out, '#', sizeof(out));
  corStringReplace("abcdefgh", "x", "y", out, 5);
  COR_CHECK_STR(out, "abcd");
  COR_CHECK(out[5] == '#');

  memset(out, '#', sizeof(out));
  corStringReplace("a-b", "-", "12345", out, 5);                         // the replacement does not fit
  COR_CHECK_STR(out, "a");
  COR_CHECK(out[5] == '#');
}
