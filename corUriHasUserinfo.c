//
// FILE            corUriHasUserinfo.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdbool.h>                           // bool
#include <string.h>                            // strstr, strcspn, memchr

#include "corBase/corUriHasUserinfo.h"         // Own interface



// -----------------------------------------------------------------------------
//
// corUriHasUserinfo -
//
bool corUriHasUserinfo(const char* uri)
{
  if (uri == NULL)
    return false;

  const char* authority = strstr(uri, "://");

  if (authority == NULL)
    return false;

  authority += 3;

  return memchr(authority, '@', strcspn(authority, "/?#")) != NULL;
}
