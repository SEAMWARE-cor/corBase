//
// FILE            corStringArrayLookupTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStringArrayLookup.h"



COR_TEST(theIndex)
{
  char* v[] = { (char*) "one", (char*) "two", (char*) "two" };

  COR_CHECK_INT(corStringArrayLookup(v, 3, "one"), 0);
  COR_CHECK_INT(corStringArrayLookup(v, 3, "two"), 1);                   // the first of them
  COR_CHECK_INT(corStringArrayLookup(v, 3, "tw"), -1);
  COR_CHECK_INT(corStringArrayLookup(v, 1, "two"), -1);
  COR_CHECK_INT(corStringArrayLookup(v, 0, "one"), -1);
}
