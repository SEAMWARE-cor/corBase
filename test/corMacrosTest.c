//
// FILE            corMacrosTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corMacros.h"



COR_TEST(macros)
{
  int v[7];

  COR_CHECK_INT(COR_VEC_SIZE(v), 7);
  COR_CHECK_INT(COR_MAX(3, 5), 5);
  COR_CHECK_INT(COR_MIN(3, 5), 3);
  COR_CHECK_STR(COR_FT(true), "true");
  COR_CHECK_STR(COR_FT(false), "false");
  COR_CHECK_STR(COR_SET(true), "set");
  COR_CHECK_STR(COR_SET(false), "unset");
}
