// setup="fd"  args="fd how error"
// CMD: setup="49" args="49 0 0"    # read (PAIR, SHUT_RD)
// CMD: setup="49" args="49 1 0"    # write (PAIR, SHUT_WR)
// CMD: setup="49" args="49 2 0"    # both (PAIR, SHUT_RDWR)
// CMD: setup="49" args="49 3 22"   # bad_how (PAIR, EINVAL)
// CMD: setup="42" args="42 1 107"  # unconnected (TCP, SHUT_WR, ENOTCONN)
// CMD: setup="43" args="43 2 107"  # datagram (UDP, SHUT_RDWR, ENOTCONN)
// CMD: setup="45" args="45 0 88"   # regular (REGULAR, SHUT_RD, ENOTSOCK)
// CMD: setup="-1" args="-1 1 9"    # bad_fd (SHUT_WR, EBADF)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int fd = ARG(0);
    if (fd != PAIR) return setup_sockets();
    return setup_pair(SOCK_STREAM | SOCK_NONBLOCK);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int how = ARG(2);
    int error = ARG(3);
    CHECK(result(stop_socket(fd, how)) == -error);
    if (fd != PAIR) return 0;
    char buf;
    int read_eof = !error && how != SHUT_WR;
    int peer_eof = !error && how != SHUT_RD;
    CHECK(result(wali_syscall_read(PAIR, &buf, 1)) == (read_eof ? 0 : -EAGAIN));
    CHECK(result(wali_syscall_read(PEER, &buf, 1)) == (peer_eof ? 0 : -EAGAIN));
    return 0;
}
#endif
