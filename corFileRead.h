//
// FILE            corFileRead.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2019 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#ifndef CORBASE_CORFILEREAD_H_
#define CORBASE_CORFILEREAD_H_



// -----------------------------------------------------------------------------
//
// corFileRead - a whole file, <base>/<relPath>, into an allocated and zero-terminated buffer, for the caller to free
//
// Returns 0; or, *bufP and *bufLenP untouched: 1 no such file (or a path of 1024 characters or more), 2 out of memory,
// 3 it cannot be read, 4 it ended before its size.
//
extern int corFileRead(char* base, char* relPath, char** bufP, int* bufLenP);

#endif  // CORBASE_CORFILEREAD_H_
