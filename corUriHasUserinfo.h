//
// FILE            corUriHasUserinfo.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
//
// SPDX-License-Identifier: Apache-2.0
//
#ifndef CORBASE_CORURIHASUSERINFO_H_
#define CORBASE_CORURIHASUSERINFO_H_

#include <stdbool.h>                           // bool



// -----------------------------------------------------------------------------
//
// corUriHasUserinfo - true when the authority of a "scheme://authority..." URI has user information ("user@",
//                     "user:password@")
//
// The authority ends at the first '/', '?' or '#' (RFC 3986 3.2): an '@' in the path, the query or the fragment is not
// user information. No "://" (or NULL) - no authority - false.
//
extern bool corUriHasUserinfo(const char* uri);

#endif  // CORBASE_CORURIHASUSERINFO_H_
