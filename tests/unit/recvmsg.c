// setup="fd type sent"  args="fd sent flags expected"
// CMD: setup="49 1 5" args="49 5 0 5"      # stream (PAIR, SOCK_STREAM)
// CMD: setup="49 1 3" args="49 3 0 3"      # partial (PAIR, SOCK_STREAM)
// CMD: setup="49 2 5" args="49 5 0 5"      # datagram (PAIR, SOCK_DGRAM)
// CMD: setup="49 2 5" args="49 5 2 5"      # peek (PAIR, SOCK_DGRAM, MSG_PEEK)
// CMD: setup="49 2 7" args="49 7 32 7"     # truncated (PAIR, SOCK_DGRAM, MSG_TRUNC)
// CMD: setup="49 2 0" args="49 0 0 0"      # empty_packet (PAIR, SOCK_DGRAM)
// CMD: setup="49 1 -1" args="49 -1 0 -11"  # would_block (PAIR, SOCK_STREAM, -EAGAIN)
// CMD: setup="45 0 -1" args="45 -1 0 -88"  # regular (REGULAR, -ENOTSOCK)
// CMD: setup="-1 0 -1" args="-1 -1 0 -9"   # bad_fd (-EBADF)

#include "socket_fixture.h"

#ifdef __wasm__
WALI_IMPORT("SYS_recvmsg") long receive_message(int, struct msghdr *, int);
#else
#define receive_message recvmsg
#endif

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 3);
    int fd = ARG(0);
    int type = ARG(1);
    int sent = ARG(2);
    if (fd != PAIR) return setup_sockets();
    CHECK(setup_pair(type | SOCK_NONBLOCK) == 0);
    if (sent >= 0) CHECK(write(PEER, "A\0BCDEF", sent) == sent);
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int sent = ARG(2);
    int flags = ARG(3);
    int expected = ARG(4);
    char buf[] = "########";
    struct iovec parts[] = {{buf + 1, 2}, {buf + 3, 0}, {buf + 4, 3}};
    struct msghdr msg = {.msg_iov = parts, .msg_iovlen = 3};
    long n = result(receive_message(fd, &msg, flags));
    CHECK(n == expected);
    if (n >= 0) CHECK(!!(msg.msg_flags & MSG_TRUNC) == (sent > 5));
    if (n <= 0) return memcmp(buf, "########", 8) != 0;
    CHECK(!memcmp(buf, n == 3 ? "#A\0#B###" : "#A\0#BCD#", 8));
    if (flags & MSG_PEEK) {
        memset(buf, 0, sizeof(buf));
        CHECK(receive_message(PAIR, &msg, 0) == 5);
        CHECK(!memcmp(buf + 1, "A\0", 2) && !memcmp(buf + 4, "BCD", 3));
    }
    return 0;
}
#endif
