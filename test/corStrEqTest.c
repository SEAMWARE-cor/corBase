//
// FILE            corStrEqTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStrEq.h"



COR_TEST(equalOrNot)
{
  COR_CHECK(corStrEq("abc", "abc") == true);
  COR_CHECK(corStrEq("", "") == true);
  COR_CHECK(corStrEq("abc", "abd") == false);
  COR_CHECK(corStrEq("abc", "ab") == false);                             // a prefix, either way
  COR_CHECK(corStrEq("ab", "abc") == false);
  COR_CHECK(corStrEq("", "a") == false);
}
