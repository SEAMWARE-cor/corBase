//
// FILE            corStringInArrayTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStringInArray.h"



COR_TEST(thereOrNot)
{
  char* v[]     = { (char*) "one", (char*) "two", NULL };
  char* empty[] = { NULL };

  COR_CHECK(corStringInArray("one", v) == true);
  COR_CHECK(corStringInArray("two", v) == true);
  COR_CHECK(corStringInArray("tw", v) == false);
  COR_CHECK(corStringInArray("one", empty) == false);
  COR_CHECK(corStringInArray(NULL, v) == false);
  COR_CHECK(corStringInArray("one", NULL) == false);
}
