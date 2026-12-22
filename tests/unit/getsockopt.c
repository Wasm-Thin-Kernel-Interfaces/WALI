// setup="fd"  args="fd option capacity expected error"
// CMD: setup="42" args="42 3 4 1 0"    # stream (TCP, SO_TYPE, SOCK_STREAM)
// CMD: setup="43" args="43 3 4 2 0"    # datagram (UDP, SO_TYPE, SOCK_DGRAM)
// CMD: setup="42" args="42 2 4 1 0"    # reuse (TCP, SO_REUSEADDR)
// CMD: setup="46" args="46 30 4 1 0"   # listener (LISTENER, SO_ACCEPTCONN)
// CMD: setup="44" args="44 39 4 1 0"   # family (LOCAL, SO_DOMAIN, AF_UNIX)
// CMD: setup="43" args="43 3 1 2 0"    # short (UDP, SO_TYPE, SOCK_DGRAM)
// CMD: setup="42" args="42 3 0 0 0"    # zero (TCP, SO_TYPE)
// CMD: setup="42" args="42 -1 4 0 92"  # bad_option (TCP, ENOPROTOOPT)
// CMD: setup="45" args="45 3 4 0 88"   # regular (REGULAR, SO_TYPE, ENOTSOCK)
// CMD: setup="-1" args="-1 3 4 0 9"    # invalid_fd (SO_TYPE, EBADF)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int fd = ARG(0);
    if (fd == LISTENER) return setup_listener(0, 0);
    CHECK(setup_sockets() == 0);
    int on = 1;
    return setsockopt(TCP, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    int option = ARG(2);
    int capacity = ARG(3);
    int want = ARG(4);
    int error = ARG(5);
    unsigned char buf[8], expected[8];
    memset(buf, 0x55, sizeof(buf));
    memcpy(expected, buf, sizeof(buf));
    socklen_t len = capacity;
    CHECK(result(get_option(fd, SOL_SOCKET, option, buf, &len)) == -error);
    if (error) return 0;
    CHECK(len == capacity);
    memcpy(expected, &want, len);
    return memcmp(buf, expected, sizeof(buf)) != 0;
}
#endif
