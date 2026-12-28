//
// FILE            corTimeIsoTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdint.h>                     // int64_t
#include <stdio.h>                      // snprintf
#include <string.h>                     // strcmp, strlen
#include <time.h>                       // gmtime_r

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corTimeIso.h"



static const char* iso(int64_t nsec, int fracDigits, bool trim)
{
  static char buf[32];
  int         len = corTimeIso(nsec, fracDigits, trim, buf);

  COR_CHECK_INT(len, strlen(buf));
  return buf;
}


COR_TEST(fractions)
{
  int64_t t = 1700000000120000000LL;                                     // .12

  COR_CHECK_STR(iso(t, 0, false), "2023-11-14T22:13:20Z");
  COR_CHECK_STR(iso(t, 3, false), "2023-11-14T22:13:20.120Z");
  COR_CHECK_STR(iso(t, 3, true),  "2023-11-14T22:13:20.12Z");
  COR_CHECK_STR(iso(t, 6, false), "2023-11-14T22:13:20.120000Z");
  COR_CHECK_STR(iso(t, 9, false), "2023-11-14T22:13:20.120000000Z");     // the longest: 31 bytes with the zero
  COR_CHECK_STR(iso(t, 12, false), "2023-11-14T22:13:20.120000000Z");
  COR_CHECK_STR(iso(t, 1, false), "2023-11-14T22:13:20.1Z");

  COR_CHECK_STR(iso(1700000000001999999LL, 3, false), "2023-11-14T22:13:20.001Z");   // cut, not rounded
  COR_CHECK_STR(iso(1700000000000999999LL, 3, false), "2023-11-14T22:13:20Z");       // zero at 3 digits: left out
  COR_CHECK_STR(iso(1700000000000000001LL, 9, true),  "2023-11-14T22:13:20.000000001Z");
}


COR_TEST(before1970)
{
  COR_CHECK_STR(iso(0, 9, true), "1970-01-01T00:00:00Z");
  COR_CHECK_STR(iso(-1, 9, true), "1969-12-31T23:59:59.999999999Z");
  COR_CHECK_STR(iso(-1000000000LL, 9, true), "1969-12-31T23:59:59Z");
  COR_CHECK_STR(iso(INT64_MIN, 9, true), "1677-09-21T00:12:43.145224192Z");
  COR_CHECK_STR(iso(INT64_MAX, 9, true), "2262-04-11T23:47:16.854775807Z");
}


COR_TEST(asGmtime)                                                       // every day of 1677-2262, libc the reference
{
  int wrong = 0;

  for (int64_t sec = -9223372000LL; sec <= 9223372000LL; sec += 86400 - 1)
  {
    time_t    t = sec;
    struct tm tm;
    char      expected[96];
    char      buf[32];

    gmtime_r(&t, &tm);
    snprintf(expected, sizeof(expected), "%04d-%02d-%02dT%02d:%02d:%02dZ", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    corTimeIso(sec * 1000000000LL, 0, false, buf);

    if ((strcmp(buf, expected) != 0) && (++wrong <= 5))
      printf("  %lld: \"%s\", gmtime: \"%s\"\n", (long long) sec, buf, expected);
  }

  COR_CHECK_INT(wrong, 0);
}
