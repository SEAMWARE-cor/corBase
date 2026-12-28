//
// FILE            corFloatTrim.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2019 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdio.h>                           // snprintf
#include <stdlib.h>                          // strtod
#include <math.h>                            // trunc, fabs, isfinite, floor, signbit
#include <string.h>                          // strcpy

#include <stdbool.h>                         // bool
#include "corBase/corFloatTrim.h"            // Own interface



// -----------------------------------------------------------------------------
//
// shortestRoundTrip - the shortest %g rendering that reads back as exactly 'd'
//
// Used where the fixed-point renderings below cannot hold the value: |d| >= 1e21
// (%.0f would print 22+ digits - and the output buffer is 31 chars, so from 1e30
// on the number was silently CUT, and read back 10x, 100x, ... too small), and
// non-zero values too small for 9 decimals (they printed as 0).
// Exponent notation is valid JSON.
//
static void shortestRoundTrip(char* floatString, double d)
{
  for (int precision = 15; precision < 17; precision++)
  {
    snprintf(floatString, 31, "%.*g", precision, d);

    if (strtod(floatString, NULL) == d)
      return;
  }

  snprintf(floatString, 31, "%.17g", d);  // Always round-trips
}



// -----------------------------------------------------------------------------
//
// digitsPush - the decimal digits of u at p, at least 'width' of them (leading zeroes); returns the end
//
static char* digitsPush(char* p, unsigned long long u, int width)
{
  char  tmp[24];
  int   n = 0;

  do
  {
    tmp[n++] = '0' + (u % 10);
    u /= 10;
  } while (u != 0);

  while (n < width)
    tmp[n++] = '0';

  while (n > 0)
    *p++ = tmp[--n];

  return p;
}



// -----------------------------------------------------------------------------
//
// fixed9Fast - "%.9f" of d, without printf, when the rounding is certain - else false
//
// d * 1e9 in double is within half an ulp of the exact product; below 1e14 that is under 0.008. A fraction more than
// 0.1 away from .5 rounds the same either way: the digits are those of printf's correctly rounded "%.9f". Anything
// else - a tie or near one, or |d| >= 1e5 - is left to snprintf.
//
static bool fixed9Fast(char* floatString, double d, int* lenP)
{
  double a = fabs(d);

  if (a >= 1e5)
    return false;

  double x    = a * 1e9;
  double fl   = floor(x);
  double frac = x - fl;

  if (fabs(frac - 0.5) < 0.1)
    return false;

  unsigned long long n = (unsigned long long) fl + ((frac > 0.5) ? 1 : 0);
  char*              p = floatString;

  if (d < 0)
    *p++ = '-';

  p    = digitsPush(p, n / 1000000000ULL, 1);
  *p++ = '.';
  p    = digitsPush(p, n % 1000000000ULL, 9);
  *p   = 0;

  *lenP = p - floatString;
  return true;
}



// -----------------------------------------------------------------------------
//
// corFloatTrim -
//
void corFloatTrim(char* floatString, double d)
{
  //
  // 0. inf and NaN have no JSON rendering - "null", as JavaScript's JSON.stringify
  //    (printf would write "inf"/"nan", which no JSON parser reads)
  //
  if (!isfinite(d))
  {
    strcpy(floatString, "null");
    return;
  }

  //
  // 1. Is there a decimal part?
  //
  double  intPart = trunc(d);
  double  dPart   = fabs(d - intPart);

  if (fabs(intPart) >= 1e21)
  {
    shortestRoundTrip(floatString, d);
    return;
  }

  //
  // Whole, as far as 9 decimals go: less than half of the last one. Without an integer part ten times that, for the
  // exponent rendering: 0.000000004 is 4e-09
  //
  if (dPart < ((intPart == 0) ? 0.000000005 : 0.0000000005))
  {
    if ((intPart == 0) && (d != 0))  // Non-zero, but too small for 9 decimals
      shortestRoundTrip(floatString, d);
    else if (fabs(intPart) < 1e18)               // exact as a long long: the digits of "%.0f"
    {
      char* p = floatString;

      if (signbit(intPart))                      // -0.0 too: "%.0f" writes "-0"
        *p++ = '-';

      p  = digitsPush(p, (unsigned long long) fabs(intPart), 1);
      *p = 0;
    }
    else
      snprintf(floatString, 31, "%.0f", intPart);

    return;
  }

  int len;

  if (fixed9Fast(floatString, d, &len) == false)
    len = snprintf(floatString, 31, "%.9f", d);

  int lastCharIx = len - 1;

  //
  // 3. Remove trailing zeroes
  //
  while (floatString[lastCharIx] == '0')
  {
    floatString[lastCharIx] = 0;
    --lastCharIx;
  }

  //
  // 4. Remove last char if it's a '.'
  //
  if (floatString[lastCharIx] == '.')
    floatString[lastCharIx] = 0;
}
