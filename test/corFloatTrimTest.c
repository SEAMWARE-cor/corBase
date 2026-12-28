//
// FILE            corFloatTrimTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <math.h>                       // INFINITY, NAN
#include <stdint.h>                     // uint64_t
#include <stdio.h>                      // snprintf
#include <stdlib.h>                     // strtod
#include <string.h>                     // strlen

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corFloatTrim.h"



static const char* trimmed(double d)
{
  static char buf[32];

  corFloatTrim(buf, d);
  return buf;
}


COR_TEST(trailingZeroesDropped)
{
  COR_CHECK_STR(trimmed(14.123), "14.123");
  COR_CHECK_STR(trimmed(14.0), "14");
  COR_CHECK_STR(trimmed(-14.0), "-14");
  COR_CHECK_STR(trimmed(100), "100");
  COR_CHECK_STR(trimmed(0), "0");
  COR_CHECK_STR(trimmed(-0.5), "-0.5");
  COR_CHECK_STR(trimmed(123456.75), "123456.75");                        // 1e5 and up: another way through the code
  COR_CHECK_STR(trimmed(-123456.75), "-123456.75");
}


COR_TEST(nineDecimalsAtMost)
{
  COR_CHECK_STR(trimmed(0.1234567891), "0.123456789");
  COR_CHECK_STR(trimmed(2.0 / 3), "0.666666667");
  COR_CHECK_STR(trimmed(0.1 + 0.2), "0.3");
  COR_CHECK_STR(trimmed(9.9999999999), "10");
  COR_CHECK_STR(trimmed(3.0000000004), "3");
  COR_CHECK_STR(trimmed(0.000000123), "0.000000123");
}


COR_TEST(theLastDecimals)                                                // 9 decimals hold them
{
  COR_CHECK_STR(trimmed(1.000000001), "1.000000001");
  COR_CHECK_STR(trimmed(1.000000004), "1.000000004");
  COR_CHECK_STR(trimmed(-7.000000003), "-7.000000003");
  COR_CHECK_STR(trimmed(250000.000000002), "250000.000000002");
}


COR_TEST(exponents)                                                      // what neither %.9f nor the buffer holds
{
  COR_CHECK_STR(trimmed(1e-12), "1e-12");
  COR_CHECK_STR(trimmed(-4e-9), "-4e-09");
  COR_CHECK_STR(trimmed(1e21), "1e+21");
  COR_CHECK_STR(trimmed(-1.5e300), "-1.5e+300");
  COR_CHECK_STR(trimmed(1e18), "1000000000000000000");
  COR_CHECK_STR(trimmed(1e20), "100000000000000000000");

  COR_CHECK(strtod(trimmed(1.7976931348623157e308), NULL) == 1.7976931348623157e308);
  COR_CHECK(strtod(trimmed(4.9406564584124654e-324), NULL) == 4.9406564584124654e-324);
  COR_CHECK(strtod(trimmed(1.0 / 3 * 1e25), NULL) == 1.0 / 3 * 1e25);
}


COR_TEST(notANumber)
{
  COR_CHECK_STR(trimmed(INFINITY), "null");
  COR_CHECK_STR(trimmed(-INFINITY), "null");
  COR_CHECK_STR(trimmed(NAN), "null");
}


COR_TEST(asPrintf)                                                       // %.9f, zeroes trimmed, is the reference
{
  uint64_t x     = 88172645463325252ULL;
  int      wrong = 0;

  for (int i = 0; i < 200000; i++)
  {
    x ^= x << 13; x ^= x >> 7; x ^= x << 17;                             // xorshift: the same numbers in every run

    double d = ((double) (int64_t) x / 9.3e18) * ((i % 3 == 0) ? 90 : (i % 3 == 1) ? 99999 : 1e9);
    char   expected[64];

    if (i % 5 == 0)                                                      // ties and near ties: n + k/2^10
      d = (double) ((int64_t) (x % 100000)) + (double) (x % 1024) / 1024;

    if ((fabs(d) < 1e-8))
      continue;

    snprintf(expected, sizeof(expected), "%.9f", d);
    for (char* e = &expected[strlen(expected) - 1]; *e == '0'; e--)
      *e = 0;
    if (expected[strlen(expected) - 1] == '.')
      expected[strlen(expected) - 1] = 0;

    if ((strcmp(trimmed(d), expected) != 0) && (++wrong <= 5))
      printf("  %.17g: \"%s\", printf: \"%s\"\n", d, trimmed(d), expected);
  }

  COR_CHECK_INT(wrong, 0);
}
