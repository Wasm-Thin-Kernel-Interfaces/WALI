// setup="fd"  args="fd backlog error"
// CMD: setup="42" args="42 5 0"   # autobind (TCP)
// CMD: setup="42" args="42 0 0"   # zero (TCP)
// CMD: setup="46" args="46 10 0"  # relisten (LISTENER)
// CMD: setup="48" args="48 1 22"  # connected (SERVER, EINVAL)
// CMD: setup="44" args="44 1 22"  # unbound_unix (LOCAL, EINVAL)
// CMD: setup="43" args="43 1 95"  # datagram (UDP, EOPNOTSUPP)
// CMD: setup="45" args="45 1 88"  # regular (REGULAR, ENOTSOCK)
// CMD: setup="-1" args="-1 1 9"   # invalid_fd (EBADF)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int fd = ARG(0);
    if (fd == LISTENER || fd == SERVER) return setup_listener(1, 1);
    return setup_sockets();
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int backlog = ARG(2);
    int error = ARG(3);
    CHECK(result(wali_syscall_listen(fd, backlog)) == -error);
    if (error) return 0;
    int accepting = 0;
    socklen_t len = sizeof(accepting);
    CHECK(get_option(fd, SOL_SOCKET, SO_ACCEPTCONN, &accepting, &len) == 0);
    return accepting != 1 || len != sizeof(accepting);
}
#endif
