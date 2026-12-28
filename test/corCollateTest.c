//
// FILE            corCollateTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL
#include <stdio.h>                      // printf

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corMacros.h"          // COR_VEC_SIZE
#include "corBase/corCollate.h"

#include "corCollateVectors.h"          // rootV, swedishV, ...: words in ICU's order



static int sign(int c)
{
  return (c > 0) - (c < 0);
}



//
// asIcu - every word against every other one
//
static void asIcu(const char* tag, const char** wordV, int words)
{
  CorCollation coll;
  int          wrong = 0;

  corCollationParse(tag, &coll);

  for (int a = 0; a < words; a++)
  {
    for (int b = 0; b < words; b++)
    {
      int c = sign(corCollate(wordV[a], wordV[b], &coll));

      if ((c != sign(a - b)) && (++wrong <= 10))
        printf("  %s: \"%s\" %s \"%s\", not so for ICU\n", tag, wordV[a], (c < 0) ? "<" : (c > 0) ? ">" : "=", wordV[b]);
    }
  }

  COR_CHECK_INT(wrong, 0);
}


COR_TEST(root)       { asIcu("en",              rootV,      COR_VEC_SIZE(rootV));      }
COR_TEST(swedish)    { asIcu("sv-SE",           swedishV,   COR_VEC_SIZE(swedishV));   }
COR_TEST(phonebook)  { asIcu("de-u-co-phonebk", phonebookV, COR_VEC_SIZE(phonebookV)); }
COR_TEST(numeric)    { asIcu("en-u-kn-true",    numericV,   COR_VEC_SIZE(numericV));   }
COR_TEST(upperFirst) { asIcu("en-u-kf-upper",   upperV,     COR_VEC_SIZE(upperV));     }
COR_TEST(lowerFirst) { asIcu("en-u-kf-lower",   lowerV,     COR_VEC_SIZE(lowerV));     }


COR_TEST(otherScripts)                                                   // after the Latin letters, by code point
{
  CorCollation coll;

  corCollationParse(NULL, &coll);
  COR_CHECK(corCollate("z", "\u03B1", &coll) < 0);                       // Greek
  COR_CHECK(corCollate("\u03B1", "\u0436", &coll) < 0);                  // Cyrillic
  COR_CHECK(corCollate("\u0436", "\u6F22", &coll) < 0);                  // Chinese
  COR_CHECK(corCollate("\u6F22", "\U0001F600", &coll) < 0);              // four bytes
}


COR_TEST(ignorable)                                                      // controls and the soft hyphen: as if not there
{
  CorCollation coll;

  corCollationParse(NULL, &coll);
  COR_CHECK(corCollate("co\u00ADraine", "corainf", &coll) < 0);
  COR_CHECK(corCollate("co\u00ADraine", "coraind", &coll) > 0);
  COR_CHECK(corCollate("co\x01raine", "coraind", &coll) > 0);
  COR_CHECK(corCollate("co\u00ADraine", "coraine", &coll) != 0);         // but not the same string
}


COR_TEST(notUtf8)                                                        // no read past the end, and an order all the same
{
  CorCollation coll;

  corCollationParse(NULL, &coll);
  COR_CHECK_INT(corCollate("a\xC3", "a\xC3", &coll), 0);                 // a sequence cut short
  COR_CHECK(corCollate("a", "a\xC3", &coll) < 0);
  COR_CHECK(sign(corCollate("\xE2\x82", "\xFF", &coll)) == -sign(corCollate("\xFF", "\xE2\x82", &coll)));
  COR_CHECK(corCollate("\xE2\x82", "\xFF", &coll) != 0);
}


static void parsed(const char* tag, CorCollationTailoring tailoring, bool numeric, CorCollationCaseFirst caseFirst)
{
  CorCollation coll;

  corCollationParse(tag, &coll);
  if (((int) coll.tailoring != (int) tailoring) || (coll.numeric != numeric) || (coll.caseFirst != caseFirst))
    printf("  tag '%s':\n", (tag != NULL) ? tag : "NULL");
  COR_CHECK_INT(coll.tailoring, tailoring);
  COR_CHECK_INT(coll.numeric, numeric);
  COR_CHECK_INT(coll.caseFirst, caseFirst);
}


COR_TEST(tags)
{
  parsed(NULL,                          CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("",                            CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("fr-FR",                       CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("sv",                          CorCollationSwedish,         false, CorCollationCaseFirstOff);
  parsed("SV-se",                       CorCollationSwedish,         false, CorCollationCaseFirstOff);
  parsed("svx",                         CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("de",                          CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("de-u-co-phonebk",             CorCollationGermanPhonebook, false, CorCollationCaseFirstOff);
  parsed("de-AT-u-kn-co-phonebk",       CorCollationGermanPhonebook, true,  CorCollationCaseFirstOff);
  parsed("en-u-co-phonebk",             CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("en-u-kn",                     CorCollationRoot,            true,  CorCollationCaseFirstOff);
  parsed("en-u-kn-true",                CorCollationRoot,            true,  CorCollationCaseFirstOff);
  parsed("en-u-kn-false",               CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("en-U-KF-Upper",               CorCollationRoot,            false, CorCollationCaseFirstUpper);
  parsed("en-u-kf-lower-kn",            CorCollationRoot,            true,  CorCollationCaseFirstLower);
  parsed("en-u-kf-false",               CorCollationRoot,            false, CorCollationCaseFirstOff);
  parsed("en-x-kn",                     CorCollationRoot,            false, CorCollationCaseFirstOff);    // not the -u- extension
  parsed("en-u-kn-x-kf-upper",          CorCollationRoot,            true,  CorCollationCaseFirstOff);
}
