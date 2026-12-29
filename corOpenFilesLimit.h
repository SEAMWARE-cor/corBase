#ifndef CORBASE_COROPENFILESLIMIT_H_
#define CORBASE_COROPENFILESLIMIT_H_

//
// FILE            corOpenFilesLimit.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//



// -----------------------------------------------------------------------------
//
// corOpenFilesLimit - the process's limit on open files (sockets among them) raised to 'wanted', or to the hard limit
//                     if that is lower; returns the limit it has then (never lowered), -1: unknown
//
extern int corOpenFilesLimit(int wanted);

#endif  // CORBASE_COROPENFILESLIMIT_H_
