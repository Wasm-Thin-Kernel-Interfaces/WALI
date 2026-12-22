// args="fd option value size expected error"
// CMD: args="42 2 1 4 1 0"         # reuse (TCP, SO_REUSEADDR)
// CMD: args="42 9 7 4 1 0"         # boolean (TCP, SO_KEEPALIVE)
// CMD: args="43 6 1 4 1 0"         # broadcast (UDP, SO_BROADCAST)
// CMD: args="42 8 8192 4 16384 0"  # recv_buf (TCP, SO_RCVBUF)
// CMD: args="42 2 1 1 0 22"        # short (TCP, SO_REUSEADDR, EINVAL)
// CMD: args="42 3 1 4 0 92"        # readonly (TCP, SO_TYPE, ENOPROTOOPT)
// CMD: args="42 -1 1 4 0 92"       # bad_option (TCP, ENOPROTOOPT)
// CMD: args="45 2 1 4 0 88"        # regular (REGULAR, SO_REUSEADDR, ENOTSOCK)
// CMD: args="-1 2 1 4 0 9"         # invalid_fd (SO_REUSEADDR, EBADF)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    return setup_sockets();
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    int fd = ARG(1);
    int option = ARG(2);
    int input_value = ARG(3);
    int size = ARG(4);
    int expected = ARG(5);
    int error = ARG(6);
    CHECK(result(set_option(fd, SOL_SOCKET, option, &input_value, size)) == -error);
    if (error) return 0;
    int value = -1;
    socklen_t len = sizeof(value);
    CHECK(get_option(fd, SOL_SOCKET, option, &value, &len) == 0);
    return len != sizeof(value) || value != expected;
}
#endif
