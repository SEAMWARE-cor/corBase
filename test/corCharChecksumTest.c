//
// FILE            corCharChecksumTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corCharChecksum.h"



COR_TEST(sumsTheBytes)
{
  char buf[] = { 1, 2, 3, 100, 100 };

  COR_CHECK_INT(corCharChecksum(buf, 3), 6);
  COR_CHECK_INT(corCharChecksum(buf, 0), 0);
  COR_CHECK_INT((unsigned char) corCharChecksum(buf, 5), 206);
}
