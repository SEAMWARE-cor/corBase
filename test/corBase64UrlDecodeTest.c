//
// FILE            corBase64UrlDecodeTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                     // memcmp

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corBase64UrlDecode.h"



COR_TEST(decodes)
{
  unsigned char out[32];

  COR_CHECK_INT(corBase64UrlDecode("eyJhIjoxfQ", 10, out), 7);
  COR_CHECK(memcmp(out, "{\"a\":1}", 7) == 0);
  COR_CHECK_INT(corBase64UrlDecode("eyJhIjoxfQ==", 12, out), 7);          // padding is taken
  COR_CHECK(memcmp(out, "{\"a\":1}", 7) == 0);
  COR_CHECK_INT(corBase64UrlDecode("-_8", 3, out), 2);                    // the two characters that are not base64's
  COR_CHECK((out[0] == 0xFB) && (out[1] == 0xFF));
  COR_CHECK_INT(corBase64UrlDecode("+/8", 3, out), 2);                    // which are taken too
  COR_CHECK((out[0] == 0xFB) && (out[1] == 0xFF));
  COR_CHECK_INT(corBase64UrlDecode("", 0, out), 0);
}


COR_TEST(refusesWhatIsNotBase64url)
{
  unsigned char out[32];

  COR_CHECK_INT(corBase64UrlDecode("ab$d", 4, out), -1);
  COR_CHECK_INT(corBase64UrlDecode("a=bc", 4, out), -1);                  // padding is at the end
  COR_CHECK_INT(corBase64UrlDecode("abcde", 5, out), -1);                 // a length no encoding has
}
