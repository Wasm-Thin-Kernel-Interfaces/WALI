#ifndef WALI_SOCKET_FIXTURE_H
#define WALI_SOCKET_FIXTURE_H

#define _GNU_SOURCE
#include "test_args.h"
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/un.h>

enum { TCP = 42, UDP, LOCAL, REGULAR, LISTENER, CLIENT, SERVER, PAIR, PEER };

#ifdef WALI_TEST_WRAPPER
static int setup_sockets(void) {
    CHECK(inherit_fd(socket(AF_INET, SOCK_STREAM, 0), TCP) == 0);
    CHECK(inherit_fd(socket(AF_INET, SOCK_DGRAM, 0), UDP) == 0);
    CHECK(inherit_fd(socket(AF_UNIX, SOCK_STREAM, 0), LOCAL) == 0);
    return inherit_fd(open("file", O_CREAT | O_RDWR, 0600), REGULAR);
}

static int setup_pair(int type) {
    int pair[2];
    CHECK(socketpair(AF_UNIX, type, 0, pair) == 0);
    CHECK(inherit_fd(pair[0], PAIR) == 0);
    return inherit_fd(pair[1], PEER);
}

// Connect before exec so an accept test never waits for a helper process.
static int setup_listener(int connect_client, int accept_client) {
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t len = sizeof(addr);
    CHECK(inherit_fd(socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0), LISTENER) == 0);
    CHECK(bind(LISTENER, (struct sockaddr *)&addr, len) == 0);
    CHECK(listen(LISTENER, 2) == 0);
    if (!connect_client) return 0;
    CHECK(getsockname(LISTENER, (struct sockaddr *)&addr, &len) == 0);
    CHECK(inherit_fd(socket(AF_INET, SOCK_STREAM, 0), CLIENT) == 0);
    CHECK(connect(CLIENT, (struct sockaddr *)&addr, len) == 0);
    if (accept_client) return inherit_fd(accept(LISTENER, NULL, NULL), SERVER);
    return 0;
}
#endif

#ifdef __wasm__
WALI_IMPORT("SYS_getsockopt") long get_option(int, int, int, void *, socklen_t *);
WALI_IMPORT("SYS_setsockopt") long set_option(int, int, int, const void *, socklen_t);
WALI_IMPORT("SYS_getpeername") long peer_name(int, void *, socklen_t *);
WALI_IMPORT("SYS_shutdown") long stop_socket(int, int);
#else
#define get_option getsockopt
#define set_option setsockopt
#define peer_name getpeername
#define stop_socket shutdown
#endif
#endif
