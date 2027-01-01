#ifndef CORBASE_TEST_MOCKS_H_
#define CORBASE_TEST_MOCKS_H_

//
// FILE            mocks.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// The system's functions that a test can replace - see COR_MOCK in corUnitTest.h. One line each: the makefile reads them.
//
#include <poll.h>                       // struct pollfd, nfds_t
#include <pthread.h>                    // pthread_t, pthread_attr_t
#include <sched.h>                      // cpu_set_t
#include <stddef.h>                     // size_t
#include <stdio.h>                      // FILE
#include <sys/epoll.h>                  // struct epoll_event
#include <sys/resource.h>               // struct rlimit
#include <sys/stat.h>                   // struct stat
#include <sys/types.h>                  // pid_t, mode_t, off_t, ssize_t

#include "corBase/corUnitTest.h"        // COR_MOCK

COR_MOCK(void*, malloc, (size_t size), (size))
COR_MOCK(void*, calloc, (size_t items, size_t size), (items, size))
COR_MOCK(void*, realloc, (void* p, size_t size), (p, size))
COR_MOCK(void*, mmap, (void* p, size_t size, int prot, int flags, int fd, off_t offset), (p, size, prot, flags, fd, offset))
COR_MOCK(int, munmap, (void* p, size_t size), (p, size))
COR_MOCK(int, mprotect, (void* p, size_t size, int prot), (p, size, prot))
COR_MOCK(int, open, (const char* path, int flags, mode_t mode), (path, flags, mode))
COR_MOCK(int, stat, (const char* path, struct stat* statP), (path, statP))
COR_MOCK(ssize_t, readlink, (const char* path, char* buf, size_t size), (path, buf, size))
COR_MOCK(FILE*, fopen, (const char* path, const char* mode), (path, mode))
COR_MOCK(int, dup2, (int fd, int fd2), (fd, fd2))
COR_MOCK(int, chdir, (const char* path), (path))
COR_MOCK(pid_t, fork, (void), ())
COR_MOCK(pid_t, setsid, (void), ())
COR_MOCK(void, _exit, (int code), (code))
COR_MOCK(int, sched_getaffinity, (pid_t pid, size_t size, cpu_set_t* setP), (pid, size, setP))
COR_MOCK(long, sysconf, (int name), (name))
COR_MOCK(int, getrlimit, (int resource, struct rlimit* limitP), (resource, limitP))
COR_MOCK(int, setrlimit, (int resource, const struct rlimit* limitP), (resource, limitP))
COR_MOCK(int, poll, (struct pollfd* fdV, nfds_t fds, int timeout), (fdV, fds, timeout))
COR_MOCK(int, epoll_ctl, (int efd, int op, int fd, struct epoll_event* evP), (efd, op, fd, evP))
COR_MOCK(int, eventfd, (unsigned int count, int flags), (count, flags))
COR_MOCK(int, pthread_create, (pthread_t* tP, const pthread_attr_t* attrP, void* (*fn)(void*), void* arg), (tP, attrP, fn, arg))

#endif  // CORBASE_TEST_MOCKS_H_
