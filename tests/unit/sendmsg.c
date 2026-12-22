// setup="type"  args="fd count flags expected"
// CMD: setup="1" args="49 3 0 5"    # stream (PAIR, SOCK_STREAM)
// CMD: setup="2" args="49 3 0 5"    # datagram (PAIR, SOCK_DGRAM)
// CMD: setup="2" args="49 1 0 2"    # single (PAIR, SOCK_DGRAM)
// CMD: setup="2" args="49 0 0 0"    # empty_iov (PAIR, SOCK_DGRAM)
// CMD: setup="2" args="49 1 1 -95"  # out_of_band (PAIR, SOCK_DGRAM, MSG_OOB, -EOPNOTSUPP)
// CMD: setup="0" args="43 1 0 -89"  # no_address (UDP, -EDESTADDRREQ)
// CMD: setup="0" args="45 1 0 -88"  # regular (REGULAR, -ENOTSOCK)
// CMD: setup="0" args="-1 1 0 -9"   # bad_fd (-EBADF)

#include "socket_fixture.h"

#ifdef __wasm__
WALI_IMPORT("SYS_sendmsg") long send_message(int, const struct msghdr *, int);
#else
#define send_message sendmsg
#endif

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int type = ARG(0);
    return type ? setup_pair(type | SOCK_NONBLOCK) : setup_sockets();
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int count = ARG(2);
    int flags = ARG(3);
    int expected = ARG(4);
    struct iovec parts[] = {{"A\0", 2}, {"skip", 0}, {"BCD", 3}};
    struct msghdr msg = {.msg_iov = count ? parts : NULL, .msg_iovlen = count};
    long n = result(send_message(fd, &msg, flags));
    CHECK(n == expected);
    if (n < 0) return 0;
    char buf[8];
    CHECK(wali_syscall_read(PEER, buf, sizeof(buf)) == n);
    return memcmp(buf, "A\0BCD", n) != 0;
}
#endif
