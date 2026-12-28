//
// FILE            corStringSortTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStringSort.h"



COR_TEST(sorts)
{
  char s[]     = "coraine";
  char twice[] = "banana";
  char one[]   = "x";
  char empty[] = "";

  corStringSort(s);     COR_CHECK_STR(s, "aceinor");
  corStringSort(twice); COR_CHECK_STR(twice, "aaabnn");
  corStringSort(one);   COR_CHECK_STR(one, "x");
  corStringSort(empty); COR_CHECK_STR(empty, "");
}
