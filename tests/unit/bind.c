// setup="fd address error"  args="fd family address error"
// CMD: setup="43 2130706433 0" args="43 2 2130706433 0"     # loopback (UDP, AF_INET, INADDR_LOOPBACK)
// CMD: setup="43 0 0" args="43 2 0 0"                       # wildcard (UDP, AF_INET, INADDR_ANY)
// CMD: setup="43 2130706433 22" args="43 2 2130706433 22"   # rebind (UDP, AF_INET, INADDR_LOOPBACK, EINVAL)
// CMD: setup="43 2130706433 97" args="43 10 2130706433 97"  # family (UDP, AF_INET6, INADDR_LOOPBACK, EAFNOSUPPORT)
// CMD: setup="44 0 0" args="44 1 0 0"                       # path (LOCAL, AF_UNIX)
// CMD: setup="44 0 98" args="44 1 0 98"                     # path_taken (LOCAL, AF_UNIX, EADDRINUSE)
// CMD: setup="44 1 0" args="44 1 1 0"                       # abstract (LOCAL, AF_UNIX)
// CMD: setup="45 2130706433 88" args="45 2 2130706433 88"   # regular (REGULAR, AF_INET, INADDR_LOOPBACK, ENOTSOCK)
// CMD: setup="-1 2130706433 9" args="-1 2 2130706433 9"     # invalid_fd (AF_INET, INADDR_LOOPBACK, EBADF)

#include "socket_fixture.h"
#include <stddef.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 3);
    int fd = ARG(0);
    unsigned address = ARG(1);
    int error = ARG(2);
    CHECK(setup_sockets() == 0);
    if (error == EADDRINUSE) return make_file("sock", "keep", 0600);
    if (error == EINVAL) {
        struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
        return bind(UDP, (void *)&addr, sizeof(addr));
    }
    if (fd == LOCAL && address) {
        static char name[32];
        snprintf(name, sizeof(name), "wali-%d", getpid());
        test_arg = name;
    }
    return 0;
}

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 3);
    int fd = ARG(0);
    unsigned address = ARG(1);
    int error = ARG(2);
    if (error == EADDRINUSE) return check_file("sock", "keep", 4);
    struct stat st;
    if (fd == LOCAL && !address) return lstat("sock", &st) || !S_ISSOCK(st.st_mode);
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc >= 5);
    int fd = ARG(1);
    int family = ARG(2);
    unsigned address = ARG(3);
    int error = ARG(4);
    if (family == AF_UNIX) {
        struct sockaddr_un addr = {.sun_family = AF_UNIX, .sun_path = "sock"};
        socklen_t len = sizeof(addr);
        if (address) {
            CHECK(argc == 6 && strlen(argv[5]) < sizeof(addr.sun_path));
            addr.sun_path[0] = 0;
            memcpy(addr.sun_path + 1, argv[5], strlen(argv[5]));
            len = offsetof(struct sockaddr_un, sun_path) + 1 + strlen(argv[5]);
        }
        CHECK(result(wali_syscall_bind(fd, &addr, len)) == -error);
        if (!address) return 0;
        struct sockaddr_un actual;
        socklen_t size = sizeof(actual);
        CHECK(!wali_syscall_getsockname(fd, &actual, &size));
        return size != len || memcmp(&actual, &addr, len);
    }
    struct sockaddr_in addr = {.sin_family = family, .sin_addr.s_addr = htonl(address)};
    CHECK(result(wali_syscall_bind(fd, &addr, sizeof(addr))) == -error);
    if (error) return 0;
    struct sockaddr_in actual;
    socklen_t size = sizeof(actual);
    CHECK(!wali_syscall_getsockname(fd, &actual, &size));
    return size != sizeof(actual) || actual.sin_family != AF_INET || !actual.sin_port ||
           actual.sin_addr.s_addr != addr.sin_addr.s_addr;
}
#endif
