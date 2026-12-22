// setup="fd error"  args="fd family size error"
// CMD: setup="42 0" args="42 2 16 0"      # loopback (TCP, AF_INET)
// CMD: setup="42 111" args="42 2 16 111"  # refused (TCP, AF_INET, ECONNREFUSED)
// CMD: setup="47 106" args="47 2 16 106"  # connected (CLIENT, AF_INET, EISCONN)
// CMD: setup="42 22" args="42 2 2 22"     # short_addr (TCP, AF_INET, EINVAL)
// CMD: setup="42 97" args="42 10 16 97"   # family (TCP, AF_INET6, EAFNOSUPPORT)
// CMD: setup="44 2" args="44 1 10 2"      # missing (LOCAL, AF_UNIX, ENOENT)
// CMD: setup="45 88" args="45 2 16 88"    # regular (REGULAR, AF_INET, ENOTSOCK)
// CMD: setup="-1 9" args="-1 2 16 9"      # invalid_fd (AF_INET, EBADF)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int fd = ARG(0);
    int error = ARG(1);
    CHECK(setup_sockets() == 0);
    if (fd != TCP && fd != CLIENT) return 0;
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t len = sizeof(addr);
    if (error == ECONNREFUSED) {
        // Reserve the port without listening. No other process can claim it.
        CHECK(inherit_fd(socket(AF_INET, SOCK_STREAM, 0), LISTENER) == 0);
        CHECK(bind(LISTENER, (void *)&addr, len) == 0);
    } else {
        CHECK(setup_listener(fd == CLIENT, 0) == 0);
    }
    CHECK(getsockname(LISTENER, (void *)&addr, &len) == 0);
    set_numeric_arg(ntohs(addr.sin_port));
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc >= 5);
    int fd = ARG(1);
    int family = ARG(2);
    int size = ARG(3);
    int error = ARG(4);
    struct sockaddr_in addr = {.sin_family = family, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    struct sockaddr_un local = {.sun_family = AF_UNIX, .sun_path = "missing"};
    if (fd == TCP || fd == CLIENT) {
        CHECK(argc == 6);
        int port = numeric_arg(argv[5]);
        CHECK(port > 0 && port <= 65535);
        addr.sin_port = htons(port);
    }
    void *dest = family == AF_UNIX ? (void *)&local : (void *)&addr;
    return result(wali_syscall_connect(fd, dest, size)) != -error;
}
#endif
