//
// FILE            corStringSplit.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2019 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#ifndef CORBASE_CORSTRINGSPLIT_H_
#define CORBASE_CORSTRINGSPLIT_H_



// -----------------------------------------------------------------------------
//
// corStringSplit - split a string into a vector; the number of items
//
// In place: each delimiter becomes a zero. Two delimiters in a row have an empty item between them, and one at the start
// or the end an empty item before or after it. An empty string (or NULL) has no items. Items past sVecLen are dropped.
//
extern int corStringSplit(char* s, char d, char** sVec, int sVecLen);

#endif  // CORBASE_CORSTRINGSPLIT_H_
