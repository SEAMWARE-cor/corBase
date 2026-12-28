//
// FILE            corUriPasswordMaskTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corUriPasswordMask.h"



COR_TEST(thePasswordIsMasked)
{
  char buf[64];

  COR_CHECK_STR(corUriPasswordMask("mongodb://u:s3cret@localhost:27017", buf, sizeof(buf)), "mongodb://u:***@localhost:27017");
  COR_CHECK_STR(corUriPasswordMask("http://u:p@ss/w@h/x?a=b@c", buf, sizeof(buf)), "http://u:***@h/x?a=b@c");   // an '@' and a '/' in it
  COR_CHECK_STR(corUriPasswordMask("u:p@proxy:3128", buf, sizeof(buf)), "u:***@proxy:3128");                     // no scheme
}


COR_TEST(noPassword)
{
  char buf[64];

  COR_CHECK_STR(corUriPasswordMask("http://u@h:80/x", buf, sizeof(buf)), "http://u@h:80/x");
  COR_CHECK_STR(corUriPasswordMask("mongodb://h1:1,h2:2/db", buf, sizeof(buf)), "mongodb://h1:1,h2:2/db");
  COR_CHECK_STR(corUriPasswordMask("", buf, sizeof(buf)), "");
  COR_CHECK_STR(corUriPasswordMask(NULL, buf, sizeof(buf)), "");
}


COR_TEST(cutToTheBuffer)
{
  char buf[64];

  COR_CHECK_STR(corUriPasswordMask("mongodb://u:s3cret@localhost", buf, 12), "mongodb://u");
  COR_CHECK_STR(corUriPasswordMask("mongodb://u:s3cret@localhost", buf, 15), "mongodb://u:**");

  buf[0] = '#';
  COR_CHECK(corUriPasswordMask("http://h", buf, 0) == buf);              // no room for anything
  COR_CHECK(buf[0] == '#');
}
