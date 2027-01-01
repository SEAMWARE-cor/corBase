#ifndef CORBASE_CORMEMORY_H_
#define CORBASE_CORMEMORY_H_

//
// FILE            corMemory.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2027 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdatomic.h>                                // atomic_int, atomic_load_explicit
#include <stdbool.h>                                  // bool
#include <stddef.h>                                   // size_t



// -----------------------------------------------------------------------------
//
// corMalloc, corCalloc, corRealloc, corStrdup - the allocation that waits for memory instead of failing
//
// What a server holds when the memory runs out is mostly requests in service, and they end: a moment later there is
// memory again. So an allocation that fails is tried again, every 10 ms, for up to the time given to corMemoryWaitSet.
// Meanwhile corMemoryShort() says so, for the server to take no new work.
//
// - Without corMemoryWaitSet they are malloc, calloc, realloc and strdup: NULL at once.
// - An allocation above 'huge' bytes never waits: it is NULL at once. One request that asks for more than there is has
//   its own error; it must not hold up all the others, nor end the process.
// - After the time: 'giveUp' is called, by one thread at a time. A server logs and ends there. If it returns, or is NULL,
//   the allocation is NULL.
//
// The thread sleeps: of a coroutine loop, all its coroutines do.
//
extern void* corMalloc(size_t size);
extern void* corCalloc(size_t items, size_t size);
extern void* corRealloc(void* p, size_t size);
extern char* corStrdup(const char* s);



// -----------------------------------------------------------------------------
//
// corMemoryWaitSet - how long an allocation waits, in milliseconds (0: not at all), and for what. At start, before the threads
//
extern void corMemoryWaitSet(int maxMs, size_t huge, void (*giveUp)(size_t size, int waitedMs));



// -----------------------------------------------------------------------------
//
// corMemoryShort - is an allocation waiting for memory right now? One load
//
extern atomic_int corMemoryWaiting;

static inline bool corMemoryShort(void)
{
  return atomic_load_explicit(&corMemoryWaiting, memory_order_relaxed) != 0;
}

#endif  // CORBASE_CORMEMORY_H_
