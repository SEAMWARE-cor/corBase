//
// FILE            corTimeTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <time.h>                       // struct timespec, time
#include <stddef.h>                     // NULL

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corTime.h"



COR_TEST(now)
{
  struct timespec t;
  time_t          before = time(NULL);

  COR_CHECK_INT(corTimeGet(&t), 0);
  COR_CHECK((t.tv_sec >= before - 1) && (t.tv_sec <= before + 5));
  COR_CHECK((t.tv_nsec >= 0) && (t.tv_nsec < 1000000000));
}


COR_TEST(difference)
{
  struct timespec start = { 10, 900000000 };
  struct timespec end   = { 12, 100000000 };                             // the nanoseconds borrow a second
  struct timespec diff;
  float           f;

  corTimeDiff(&start, &end, &diff, &f);
  COR_CHECK_INT(diff.tv_sec, 1);
  COR_CHECK_INT(diff.tv_nsec, 200000000);
  COR_CHECK((f > 1.19f) && (f < 1.21f));

  corTimeDiff(&start, &start, &diff, NULL);
  COR_CHECK_INT(diff.tv_sec, 0);
  COR_CHECK_INT(diff.tv_nsec, 0);
}


COR_TEST(accumulate)
{
  struct timespec total = { 1, 600000000 };
  struct timespec part  = { 2, 700000000 };
  float           f;

  corTimeAccumulate(&total, &part, &f);
  COR_CHECK_INT(total.tv_sec, 4);
  COR_CHECK_INT(total.tv_nsec, 300000000);
  COR_CHECK((f > 4.29f) && (f < 4.31f));

  corTimeAccumulate(&total, &part, NULL);
  COR_CHECK_INT(total.tv_sec, 7);
  COR_CHECK_INT(total.tv_nsec, 0);
}
