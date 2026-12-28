//
// FILE            corCrc32cTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdint.h>                     // uint32_t

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corCrc32c.h"

//
// The source itself, for its static functions - corCrc32c by another name, as the library has it too
//
#define corCrc32c corCrc32cOfThisFile
#include "corBase/corCrc32c.c"
#undef corCrc32c



COR_TEST(checkValue)
{
  COR_CHECK_INT(corCrc32c(0, "123456789", 9), 0xE3069283);               // the CRC catalogue's, for CRC-32C
  COR_CHECK_INT(corCrc32c(0, "", 0), 0);
}


COR_TEST(rfc3720Vectors)                                                 // iSCSI, appendix B.4
{
  unsigned char zeroes[32] = { 0 };
  unsigned char ones[32];
  unsigned char up[32];
  unsigned char down[32];

  for (int i = 0; i < 32; i++)
  {
    ones[i] = 0xFF;
    up[i]   = i;
    down[i] = 31 - i;
  }

  COR_CHECK_INT(corCrc32c(0, zeroes, 32), 0x8A9136AA);
  COR_CHECK_INT(corCrc32c(0, ones,   32), 0x62A8AB43);
  COR_CHECK_INT(corCrc32c(0, up,     32), 0x46DD794E);
  COR_CHECK_INT(corCrc32c(0, down,   32), 0x113FDB5C);
}


COR_TEST(inPiecesTheSame)
{
  char big[1000];

  for (int i = 0; i < 1000; i++)
    big[i] = (char) (i * 7);

  uint32_t whole = corCrc32c(0, big, 1000);
  bool     same  = true;

  for (int cut = 0; cut <= 1000; cut++)
    same = same && (corCrc32c(corCrc32c(0, big, cut), &big[cut], 1000 - cut) == whole);

  COR_CHECK(same);
  COR_CHECK(whole != corCrc32c(0, big, 999));
}


COR_TEST(theTableAndTheInstruction)                                      // the same value: a file goes from one machine to another
{
  unsigned char buf[300];
  bool          same = true;

  for (int i = 0; i < 300; i++)
    buf[i] = (unsigned char) (i * 31 + (i >> 3));

  for (int len = 0; len <= 300; len++)
    same = same && (~crcSoftware(~0u, buf, len) == corCrc32c(0, buf, len));

  COR_CHECK(same);
  COR_CHECK_INT(~crcSoftware(~0u, (const unsigned char*) "123456789", 9), 0xE3069283);
  COR_CHECK_INT(corCrc32cOfThisFile(0, "123456789", 9), 0xE3069283);
}
