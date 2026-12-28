//
// FILE            corCharCountTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corCharCount.h"



COR_TEST(countsTheCharacter)
{
  COR_CHECK_INT(corCharCount((char*) "a,b,,c", ','), 3);
  COR_CHECK_INT(corCharCount((char*) "abc", ','), 0);
  COR_CHECK_INT(corCharCount((char*) "", ','), 0);
}
