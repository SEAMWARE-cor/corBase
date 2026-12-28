//
// FILE            corHeaderIsCredentialTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corHeaderIsCredential.h"



COR_TEST(credentials)
{
  COR_CHECK(corHeaderIsCredential("Authorization"));
  COR_CHECK(corHeaderIsCredential("Proxy-Authorization"));
  COR_CHECK(corHeaderIsCredential("Cookie"));
  COR_CHECK(corHeaderIsCredential("SET-COOKIE"));                        // any case
  COR_CHECK(corHeaderIsCredential("x-auth-token"));
  COR_CHECK(corHeaderIsCredential("fiware-token"));
}


COR_TEST(others)
{
  COR_CHECK(corHeaderIsCredential("Content-Type") == false);
  COR_CHECK(corHeaderIsCredential("Authorizatio") == false);
  COR_CHECK(corHeaderIsCredential("Authorizations") == false);
  COR_CHECK(corHeaderIsCredential("") == false);
  COR_CHECK(corHeaderIsCredential(NULL) == false);
}
