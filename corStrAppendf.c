//
// FILE            corStrAppendf.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdarg.h>                              // va_list, va_start, va_end
#include <stdbool.h>                             // bool
#include <stdio.h>                               // vsnprintf

#include "corBase/corStrAppendf.h"               // Own interface



// -----------------------------------------------------------------------------
//
// corStrAppendf -
//
bool corStrAppendf(char* buf, int size, int* posP, const char* format, ...)
{
  if (size <= 0)
    return false;

  int pos = *posP;

  if ((pos < 0) || (pos >= size - 1))           // full (or a position outside the buffer): nothing more fits
  {
    *posP = (pos < 0) ? 0 : size - 1;
    buf[*posP] = 0;
    return false;
  }

  va_list ap;

  va_start(ap, format);
  int n = vsnprintf(&buf[pos], (size_t) (size - pos), format, ap);
  va_end(ap);

  if (n < 0)                                    // an encoding error: nothing appended
  {
    buf[pos] = 0;
    return false;
  }

  if (n >= size - pos)                          // truncated: what fitted stays, the position is the last byte
  {
    *posP = size - 1;
    return false;
  }

  *posP = pos + n;
  return true;
}
