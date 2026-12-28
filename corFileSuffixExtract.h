#ifndef CORBASE_CORFILESUFFIXEXTRACT_H_
#define CORBASE_CORFILESUFFIXEXTRACT_H_

// 
// FILE            corFileSuffixExtract.h
// 
// AUTHOR          Ken Zangelin
// 
// Copyright 2019 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdbool.h>                    // bool



// -----------------------------------------------------------------------------
//
// corFileSuffixExtract - what follows the last dot of a file's name; NULL: no suffix
//
// len: the length of fileName, -1 for strlen. destructive: the dot becomes a zero, and the suffix is in fileName;
// else it is a copy, for the caller to free. A dot in a directory, or the one that starts a hidden file's name, is no suffix.
//
extern char* corFileSuffixExtract(char* fileName, int len, bool destructive);

#endif  // CORBASE_CORFILESUFFIXEXTRACT_H_
