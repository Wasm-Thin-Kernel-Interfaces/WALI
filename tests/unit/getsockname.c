// setup="fd"  args="fd capacity error"
// CMD: setup="47" args="47 16 0"   # client (CLIENT)
// CMD: setup="48" args="48 16 0"   # server (SERVER)
// CMD: setup="47" args="47 2 0"    # truncate (CLIENT)
// CMD: setup="48" args="48 0 0"    # length_only (SERVER)
// CMD: setup="49" args="49 16 0"   # local_pair (PAIR)
// CMD: setup="45" args="45 16 88"  # regular (REGULAR, ENOTSOCK)
// CMD: setup="-1" args="-1 16 9"   # invalid_fd (EBADF)
// CMD: setup="42" args="42 16 0"   # unbound (TCP)
// CMD: setup="46" args="46 16 0"   # listener (LISTENER)
// CMD: setup="44" args="44 16 0"   # local (LOCAL)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int fd = ARG(0);
    if (fd == PAIR) return setup_pair(SOCK_STREAM);
    if (fd == CLIENT || fd == SERVER || fd == LISTENER) {
        CHECK(setup_listener(1, 1) == 0);
        struct sockaddr_in addr;
        socklen_t len = sizeof(addr);
        CHECK(getsockname(fd, (void *)&addr, &len) == 0);
        set_numeric_arg(ntohs(addr.sin_port));
        return 0;
    }
    return setup_sockets();
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc >= 4);
    int fd = ARG(1);
    int capacity = ARG(2);
    int error = ARG(3);
    struct sockaddr_in addr;
    memset(&addr, 0x55, sizeof(addr));
    socklen_t len = capacity;
    CHECK(result(wali_syscall_getsockname(fd, &addr, &len)) == -error);
    if (error) return 0;
    int local = fd == LOCAL || fd == PAIR;
    CHECK(len == (local ? sizeof(sa_family_t) : sizeof(addr)));
    if (capacity >= 2) CHECK(addr.sin_family == (local ? AF_UNIX : AF_INET));
    for (size_t i = capacity; i < sizeof(addr); i++) CHECK(((char *)&addr)[i] == 0x55);
    if (local || capacity < sizeof(addr)) return 0;
    if (fd == TCP) return addr.sin_port != 0 || addr.sin_addr.s_addr != INADDR_ANY;
    CHECK(argc == 5 && ntohs(addr.sin_port) == numeric_arg(argv[4]));
    return addr.sin_addr.s_addr != htonl(INADDR_LOOPBACK);
}
#endif
