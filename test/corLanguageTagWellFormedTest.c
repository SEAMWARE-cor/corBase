//
// FILE            corLanguageTagWellFormedTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corLanguageTagWellFormed.h"



COR_TEST(wellFormed)
{
  COR_CHECK(corLanguageTagWellFormed("en"));
  COR_CHECK(corLanguageTagWellFormed("klingons"));                       // 8 letters
  COR_CHECK(corLanguageTagWellFormed("en-US"));
  COR_CHECK(corLanguageTagWellFormed("zh-Hans-CN"));
  COR_CHECK(corLanguageTagWellFormed("de-CH-1901"));
  COR_CHECK(corLanguageTagWellFormed("und-u-ks-identic"));
  COR_CHECK(corLanguageTagWellFormed("x-whatever"));
  COR_CHECK(corLanguageTagWellFormed("i-klingon"));
}


COR_TEST(malformed)
{
  COR_CHECK(corLanguageTagWellFormed("") == false);
  COR_CHECK(corLanguageTagWellFormed("e") == false);
  COR_CHECK(corLanguageTagWellFormed("x") == false);
  COR_CHECK(corLanguageTagWellFormed("x-") == false);
  COR_CHECK(corLanguageTagWellFormed("abcdefghi") == false);             // 9 letters
  COR_CHECK(corLanguageTagWellFormed("en-") == false);
  COR_CHECK(corLanguageTagWellFormed("en--US") == false);
  COR_CHECK(corLanguageTagWellFormed("en-abcdefghi") == false);
  COR_CHECK(corLanguageTagWellFormed("en_US") == false);
  COR_CHECK(corLanguageTagWellFormed("e1") == false);
  COR_CHECK(corLanguageTagWellFormed("en US") == false);
  COR_CHECK(corLanguageTagWellFormed("*") == false);
  COR_CHECK(corLanguageTagWellFormed("sv\xC3\xA5") == false);            // UTF-8
}
