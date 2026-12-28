//
// FILE            corStringArrayJoinTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                     // memset

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStringArrayJoin.h"



COR_TEST(joins)
{
  char* v[] = { (char*) "one", (char*) "two", (char*) "three" };
  char  out[32];

  corStringArrayJoin(out, sizeof(out), v, 3, ",");     COR_CHECK_STR(out, "one,two,three");
  corStringArrayJoin(out, sizeof(out), v, 3, " - ");   COR_CHECK_STR(out, "one - two - three");
  corStringArrayJoin(out, sizeof(out), v, 3, NULL);    COR_CHECK_STR(out, "onetwothree");
  corStringArrayJoin(out, sizeof(out), v, 1, ",");     COR_CHECK_STR(out, "one");
  corStringArrayJoin(out, sizeof(out), v, 0, ",");     COR_CHECK_STR(out, "");
}


COR_TEST(neverPastTheBuffer)
{
  char* v[] = { (char*) "one", (char*) "two", (char*) "three" };
  char  out[16];

  for (int len = 1; len <= 14; len++)
  {
    memset(out, '#', sizeof(out));
    corStringArrayJoin(out, len, v, 3, ",");
    COR_CHECK(((int) strlen(out) < len) && (out[len] == '#'));
    COR_CHECK(strncmp(out, "one,two,three", strlen(out)) == 0);
  }

  COR_CHECK_STR(out, "one,two,three");                                   // 14: just enough
}
