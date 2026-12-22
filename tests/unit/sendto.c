// setup="fd"  args="fd length family address_size expected"
// CMD: setup="43" args="43 5 2 16 5"     # udp (UDP, AF_INET)
// CMD: setup="43" args="43 0 2 16 0"     # empty (UDP, AF_INET)
// CMD: setup="49" args="49 3 0 0 3"      # connected (PAIR)
// CMD: setup="43" args="43 1 0 0 -89"    # no_address (UDP, -EDESTADDRREQ)
// CMD: setup="43" args="43 1 10 16 -97"  # bad_family (UDP, AF_INET6, -EAFNOSUPPORT)
// CMD: setup="43" args="43 1 2 2 -22"    # short_addr (UDP, AF_INET, -EINVAL)
// CMD: setup="45" args="45 1 0 0 -88"    # regular (REGULAR, -ENOTSOCK)
// CMD: setup="-1" args="-1 1 0 0 -9"     # invalid_fd (-EBADF)

#include "socket_fixture.h"

#ifdef __wasm__
WALI_IMPORT("SYS_sendto") long send_bytes(int, const void *, size_t, int, const void *, socklen_t);
WALI_IMPORT("SYS_recvfrom") long receive(int, void *, size_t, int, void *, socklen_t *);
#else
#define send_bytes sendto
#define receive recvfrom
#endif

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int fd = ARG(0);
    if (fd == PAIR) return setup_pair(SOCK_DGRAM);
    CHECK(setup_sockets() == 0);
    if (fd != UDP) return 0;
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t len = sizeof(addr);
    CHECK(inherit_fd(socket(AF_INET, SOCK_DGRAM, 0), PEER) == 0);
    CHECK(!bind(PEER, (void *)&addr, len) && !getsockname(PEER, (void *)&addr, &len));
    set_numeric_arg(ntohs(addr.sin_port));
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc >= 6);
    int fd = ARG(1);
    int length = ARG(2);
    int family = ARG(3);
    int address_size = ARG(4);
    int expected = ARG(5);
    struct sockaddr_in addr = {.sin_family = family, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    if (fd == UDP) {
        CHECK(argc == 7);
        int port = numeric_arg(argv[6]);
        CHECK(port > 0 && port <= 65535);
        addr.sin_port = htons(port);
    }
    long n = result(send_bytes(fd, "A\0BCD", length, MSG_DONTWAIT,
                               family ? (void *)&addr : NULL, address_size));
    CHECK(n == expected);
    if (n < 0) return 0;
    char buf[8];
    CHECK(receive(PEER, buf, sizeof(buf), MSG_DONTWAIT, NULL, NULL) == n);
    return memcmp(buf, "A\0BCD", n) != 0;
}
#endif
