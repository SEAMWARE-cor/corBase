//
// FILE            corStringSplitTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL
#include <stdlib.h>                     // free
#include <string.h>                     // strdup

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corStringSplit.h"



//
// split - the items of a copy on the heap: a read past its end is an error for the sanitizers and valgrind
//
static char* copy  = NULL;
static char* itemV[8];

static int split(const char* s, int size)
{
  free(copy);
  copy = strdup(s);

  for (int ix = 0; ix < 8; ix++)
    itemV[ix] = NULL;

  return corStringSplit(copy, ',', itemV, size);
}


COR_TEST(items)
{
  COR_CHECK_INT(split("name,type,value", 8), 3);
  COR_CHECK_STR(itemV[0], "name");
  COR_CHECK_STR(itemV[1], "type");
  COR_CHECK_STR(itemV[2], "value");

  COR_CHECK_INT(split("name", 8), 1);
  COR_CHECK_STR(itemV[0], "name");
  free(copy);
}


COR_TEST(emptyItems)
{
  COR_CHECK_INT(split("a,,b", 8), 3);
  COR_CHECK_STR(itemV[0], "a");
  COR_CHECK_STR(itemV[1], "");
  COR_CHECK_STR(itemV[2], "b");

  COR_CHECK_INT(split("a,b,", 8), 3);                                    // the last one, at the end of the string
  COR_CHECK_STR(itemV[1], "b");
  COR_CHECK_STR(itemV[2], "");

  COR_CHECK_INT(split(",a", 8), 2);
  COR_CHECK_STR(itemV[0], "");
  COR_CHECK_STR(itemV[1], "a");

  COR_CHECK_INT(split(",", 8), 2);
  COR_CHECK_INT(split(",,,", 8), 4);
  COR_CHECK_STR(itemV[3], "");
  free(copy);
}


COR_TEST(noString)
{
  char* v[2];

  COR_CHECK_INT(split("", 8), 0);
  COR_CHECK_INT(corStringSplit(NULL, ',', v, 2), 0);
  free(copy);
}


COR_TEST(moreItemsThanRoom)                                              // the first ones; what follows is dropped
{
  COR_CHECK_INT(split("a,b,c,d", 2), 2);
  COR_CHECK_STR(itemV[0], "a");
  COR_CHECK_STR(itemV[1], "b");
  COR_CHECK(itemV[2] == NULL);
  free(copy);
}
