//
// FILE            corLinuxTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#ifndef _GNU_SOURCE
#define _GNU_SOURCE                             // accept4, pipe2
#endif
#include <fcntl.h>                      // fcntl
#include <netinet/in.h>                 // sockaddr_in
#include <stdlib.h>                     // mkstemp
#include <string.h>                     // memcmp
#include <sys/socket.h>                 // accept4, socketpair
#include <unistd.h>                     // read, write, close

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corBase/corLinux.h"



//
// On Linux these are the system's own calls; on macOS corLinux.c's. The same test, the same answers
//
COR_TEST(epollOnAPipe)
{
  int                efd = epoll_create1(EPOLL_CLOEXEC);
  int                fdV[2];
  struct epoll_event ev = { .events = EPOLLIN, .data.u64 = 0 };
  struct epoll_event evV[4];

  COR_CHECK_INT(pipe2(fdV, O_CLOEXEC | O_NONBLOCK), 0);
  COR_CHECK((fcntl(fdV[0], F_GETFD) & FD_CLOEXEC) != 0);
  COR_CHECK((fcntl(fdV[1], F_GETFL) & O_NONBLOCK) != 0);

  ev.data.fd = fdV[0];
  COR_CHECK_INT(epoll_ctl(efd, EPOLL_CTL_ADD, fdV[0], &ev), 0);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 0), 0);

  COR_CHECK_INT(write(fdV[1], "x", 1), 1);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 1000), 1);
  COR_CHECK((evV[0].events & EPOLLIN) != 0);
  COR_CHECK_INT(evV[0].data.fd, fdV[0]);

  COR_CHECK_INT(epoll_ctl(efd, EPOLL_CTL_DEL, fdV[0], NULL), 0);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 0), 0);
}


COR_TEST(oneShot)                                                        // one event, then none until it is asked for again
{
  int                efd = epoll_create1(0);
  int                fdV[2];
  struct epoll_event ev = { .events = EPOLLIN | EPOLLONESHOT, .data.u64 = 0 };
  struct epoll_event evV[4];

  COR_CHECK_INT(pipe(fdV), 0);
  ev.data.fd = fdV[0];
  COR_CHECK_INT(epoll_ctl(efd, EPOLL_CTL_ADD, fdV[0], &ev), 0);
  COR_CHECK_INT(write(fdV[1], "x", 1), 1);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 1000), 1);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 0), 0);
  COR_CHECK_INT(epoll_ctl(efd, EPOLL_CTL_MOD, fdV[0], &ev), 0);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 1000), 1);
}


COR_TEST(theEventfd)
{
  int                efd = epoll_create1(0);
  int                fd  = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
  struct epoll_event ev  = { .events = EPOLLIN, .data.u64 = 0 };
  struct epoll_event evV[4];
  char               buf[64];

  COR_CHECK(fd >= 0);
  COR_CHECK_INT(epoll_ctl(efd, EPOLL_CTL_ADD, fd, &ev), 0);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 0), 0);
  corEventfdSignal(fd);
  corEventfdSignal(fd);
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 1000), 1);
  COR_CHECK(read(fd, buf, sizeof(buf)) > 0);                             // both signals taken with one read
  COR_CHECK_INT(epoll_wait(efd, evV, 4, 0), 0);
  COR_CHECK_INT(corEventfdClose(fd), 0);
}


COR_TEST(acceptAndSendfile)
{
  int                listenFd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
  int                clientFd = socket(AF_INET, SOCK_STREAM, 0);
  struct sockaddr_in addr     = { .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
  socklen_t          addrLen  = sizeof(addr);
  char               path[]   = "/tmp/corBaseTest.XXXXXX";
  int                fileFd   = mkstemp(path);
  off_t              offset   = 2;
  char               buf[16]  = { 0 };

  COR_CHECK((fcntl(listenFd, F_GETFD) & FD_CLOEXEC) != 0);
  COR_CHECK_INT(bind(listenFd, (struct sockaddr*) &addr, sizeof(addr)), 0);    // port 0: a free one
  COR_CHECK_INT(listen(listenFd, 5), 0);
  COR_CHECK_INT(getsockname(listenFd, (struct sockaddr*) &addr, &addrLen), 0);
  COR_CHECK_INT(connect(clientFd, (struct sockaddr*) &addr, sizeof(addr)), 0);

  int fd = accept4(listenFd, NULL, NULL, SOCK_NONBLOCK | SOCK_CLOEXEC);

  COR_CHECK(fd >= 0);
  COR_CHECK((fcntl(fd, F_GETFL) & O_NONBLOCK) != 0);
  COR_CHECK((fcntl(fd, F_GETFD) & FD_CLOEXEC) != 0);

  COR_CHECK_INT(write(fileFd, "0123456789", 10), 10);
  COR_CHECK_INT(sendfile(fd, fileFd, &offset, 5), 5);                    // from the offset, which moves
  COR_CHECK_INT(offset, 7);
  COR_CHECK_INT(recv(clientFd, buf, 5, MSG_WAITALL), 5);
  COR_CHECK_STR(buf, "23456");

  unlink(path);
}
