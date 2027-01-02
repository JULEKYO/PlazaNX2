/* SPDX-License-Identifier: ISC
 * Recording socket API for tests/test_https_client.c. Never opens a socket. */
#ifndef PLZ_STUB_SOCKET_H
#define PLZ_STUB_SOCKET_H
#include <stddef.h>
#include <stdint.h>
#define AF_INET 2
#define AF_INET6 28
#define SOCK_STREAM 1
#define IPPROTO_TCP 6
#define SOL_SOCKET 1
#define SO_ERROR 4
typedef unsigned stub_socklen;
#define socklen_t stub_socklen
struct in_addr { uint32_t s_addr; };
struct sockaddr { uint16_t sa_family; char data[14]; };
struct sockaddr_in { uint16_t sin_family, sin_port; struct in_addr sin_addr; char zero[8]; };
#define socket stub_socket
#define connect stub_connect
#define getsockopt stub_getsockopt
int socket(int, int, int);
int connect(int, const struct sockaddr *, socklen_t);
int getsockopt(int, int, int, void *, socklen_t *);
#endif
