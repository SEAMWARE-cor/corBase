//
// FILE            corUriHasUserinfoTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stddef.h>                     // NULL

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corUriHasUserinfo.h"



COR_TEST(userinfo)
{
  COR_CHECK(corUriHasUserinfo("http://u:p@h:8080/x") == true);
  COR_CHECK(corUriHasUserinfo("https://u@h/x") == true);
  COR_CHECK(corUriHasUserinfo("http://h:8080/users/@me?a=b@c#d@e") == false);   // an '@' further on is not one
  COR_CHECK(corUriHasUserinfo("http://h?a@b") == false);
  COR_CHECK(corUriHasUserinfo("http://h:8080") == false);
  COR_CHECK(corUriHasUserinfo("urn:ngsi-ld:self") == false);
  COR_CHECK(corUriHasUserinfo("") == false);
  COR_CHECK(corUriHasUserinfo(NULL) == false);
}
