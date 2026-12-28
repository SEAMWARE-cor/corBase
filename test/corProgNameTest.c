//
// FILE            corProgNameTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corProgName.h"



COR_TEST(withoutTheDirectories)
{
  COR_CHECK_STR(corProgName((char*) "/usr/local/bin/coraine"), "coraine");
  COR_CHECK_STR(corProgName((char*) "./coraine"), "coraine");
  COR_CHECK_STR(corProgName((char*) "coraine"), "coraine");
  COR_CHECK_STR(corProgName((char*) "bin/"), "");
  COR_CHECK_STR(corProgName((char*) ""), "EMPTY PROGNAME");
  COR_CHECK_STR(corProgName(NULL), "NO PROGNAME");
}
