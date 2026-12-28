//
// FILE            corSizeTextTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                     // strlen

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corSizeText.h"



COR_TEST(wholeUnitsRoundedDown)
{
  char buf[32];

  COR_CHECK_STR(corSizeText(64 * 1024 * 1024, buf, sizeof(buf)), "64 MiB");
  COR_CHECK_STR(corSizeText(4096ULL << 20, buf, sizeof(buf)), "4096 MiB");
  COR_CHECK_STR(corSizeText((1 << 20) + (1 << 19), buf, sizeof(buf)), "1 MiB");
  COR_CHECK_STR(corSizeText((1 << 20) - 1, buf, sizeof(buf)), "1023 KiB");
  COR_CHECK_STR(corSizeText(64 * 1024, buf, sizeof(buf)), "64 KiB");
  COR_CHECK_STR(corSizeText(1023, buf, sizeof(buf)), "1023 B");
  COR_CHECK_STR(corSizeText(0, buf, sizeof(buf)), "0 B");
}
