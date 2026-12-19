#ifndef CORBASE_CORSTRAPPENDF_H_
#define CORBASE_CORSTRAPPENDF_H_

//
// FILE            corStrAppendf.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdbool.h>                             // bool



// -----------------------------------------------------------------------------
//
// corStrAppendf - printf-formatted text appended at *posP in buf, a buffer of 'size' bytes: false if it did not fit
//
// The bounded form of "pos += snprintf(buf + pos, size - pos, ...)". That idiom, once a call truncates, leaves pos
// past size: size - pos goes negative, as a size_t enormous, and the next call writes past the buffer.
//
// Here *posP never passes size - 1 and buf stays zero-terminated. After a false, buf holds what fitted and *posP is
// size - 1, so every later call appends nothing and returns false too: a caller may append in a loop and check
// once, at the end - or after each call.
//
extern bool corStrAppendf(char* buf, int size, int* posP, const char* format, ...) __attribute__((format(printf, 4, 5)));

#endif  // CORBASE_CORSTRAPPENDF_H_
