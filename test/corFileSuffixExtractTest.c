//
// FILE            corFileSuffixExtractTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdlib.h>                     // free

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corFileSuffixExtract.h"



COR_TEST(theSuffix)
{
  char  destroyed[] = "broker.tar.gz";
  char* suffix      = corFileSuffixExtract((char*) "broker.tar.gz", -1, false);

  COR_CHECK_STR(suffix, "gz");
  free(suffix);

  COR_CHECK_STR(corFileSuffixExtract(destroyed, -1, true), "gz");        // in place
  COR_CHECK_STR(destroyed, "broker.tar");
  COR_CHECK_STR(corFileSuffixExtract(destroyed, 10, true), "tar");       // with the length given
}


COR_TEST(none)
{
  char empty[]     = "";
  char noDot[]     = "broker";
  char hidden[]    = ".bashrc";
  char directory[] = "conf.d/broker";
  char hidden2[]   = "etc/.bashrc";

  COR_CHECK_STR(corFileSuffixExtract(empty, -1, true), NULL);
  COR_CHECK_STR(corFileSuffixExtract(noDot, -1, true), NULL);
  COR_CHECK_STR(corFileSuffixExtract(hidden, -1, true), NULL);           // a hidden file's dot starts its name
  COR_CHECK_STR(corFileSuffixExtract(directory, -1, true), NULL);        // the directory's dot
  COR_CHECK_STR(corFileSuffixExtract(hidden2, -1, true), NULL);
  COR_CHECK_STR(directory, "conf.d/broker");
}
