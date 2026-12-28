//
// FILE            corStrAppendfTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                     // memset
#include <wchar.h>                      // wchar_t

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStrAppendf.h"



COR_TEST(appends)
{
  char buf[32];
  int  pos = 0;

  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "%s=%d", "a", 1) == true);
  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "&%s=%d", "b", 22) == true);
  COR_CHECK_STR(buf, "a=1&b=22");
  COR_CHECK_INT(pos, 8);
}


COR_TEST(fullStaysFull)
{
  char buf[12];
  int  pos = 0;

  memset(buf, '#', sizeof(buf));                                         // the last two bytes are not the buffer's
  COR_CHECK(corStrAppendf(buf, 10, &pos, "12345") == true);
  COR_CHECK(corStrAppendf(buf, 10, &pos, "6789") == true);               // exactly full
  COR_CHECK_INT(pos, 9);
  COR_CHECK(corStrAppendf(buf, 10, &pos, "x") == false);
  COR_CHECK(corStrAppendf(buf, 10, &pos, "yyyyyyyyyyyyyyyy") == false);
  COR_CHECK_STR(buf, "123456789");
  COR_CHECK_INT(pos, 9);
  COR_CHECK((buf[10] == '#') && (buf[11] == '#'));
}


COR_TEST(whatFitsIsKept)
{
  char buf[8];
  int  pos = 0;

  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "abcdefghijkl") == false);
  COR_CHECK_STR(buf, "abcdefg");
  COR_CHECK_INT(pos, 7);
}


COR_TEST(positionsOutsideTheBuffer)
{
  char buf[8] = "abc";
  int  pos    = 100;

  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "x") == false);
  COR_CHECK_INT(pos, 7);

  pos = -1;
  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "x") == false);
  COR_CHECK_INT(pos, 0);
  COR_CHECK_STR(buf, "");

  COR_CHECK(corStrAppendf(buf, 0, &pos, "x") == false);
}


COR_TEST(anEncodingError)                                                // vsnprintf fails: nothing appended
{
  char    buf[32]   = "";
  int     pos       = 0;
  wchar_t invalid[] = { 0x7FFFFFFF, 0 };

  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "abc") == true);
  COR_CHECK(corStrAppendf(buf, sizeof(buf), &pos, "de%ls", invalid) == false);
  COR_CHECK_STR(buf, "abc");
  COR_CHECK_INT(pos, 3);
}
