#ifndef CORBASE_CORSTRINGREPLACE_H_
#define CORBASE_CORSTRINGREPLACE_H_

// 
// FILE            corStringReplace.h
// 
// AUTHOR          Ken Zangelin
// 
// Copyright 2020 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//



// -----------------------------------------------------------------------------
//
// corStringReplace - 'in' with every 'replace' replaced by 'with', in out (outLen bytes, cut to fit, zero-terminated)
//
// An empty 'replace' replaces nothing. Returns out.
//
extern char* corStringReplace(const char* in, const char* replace, const char* with, char* out, int outLen);

#endif  // CORBASE_CORSTRINGREPLACE_H_
