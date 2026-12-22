// setup="fd error"  args="fd flags capacity error"
// CMD: setup="46 0" args="46 0 16 0"       # peer (LISTENER)
// CMD: setup="46 0" args="46 0 -1 0"       # null_address (LISTENER)
// CMD: setup="46 0" args="46 0 2 0"        # truncate (LISTENER)
// CMD: setup="46 0" args="46 0 0 0"        # length_only (LISTENER)
// CMD: setup="46 11" args="46 0 16 11"     # would_block (LISTENER, EAGAIN)
// CMD: setup="42 22" args="42 0 16 22"     # not_listening (TCP, EINVAL)
// CMD: setup="43 95" args="43 0 16 95"     # datagram (UDP, EOPNOTSUPP)
// CMD: setup="45 88" args="45 0 16 88"     # regular (REGULAR, ENOTSOCK)
// CMD: setup="-1 9" args="-1 0 16 9"       # invalid_fd (EBADF)
// CMD: setup="46 0" args="46 524288 16 0"  # cloexec (LISTENER, SOCK_CLOEXEC)
// CMD: setup="46 0" args="46 2048 16 0"    # nonblock (LISTENER, SOCK_NONBLOCK)
// CMD: setup="46 0" args="46 526336 16 0"  # combined (LISTENER, SOCK_NONBLOCK|SOCK_CLOEXEC)
// CMD: setup="46 22" args="46 1024 16 22"  # bad_flags (LISTENER, O_APPEND, EINVAL)

#include "socket_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int fd = ARG(0);
    int error = ARG(1);
    if (fd != LISTENER) return setup_sockets();
    return setup_listener(error != EAGAIN, 0);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int source_fd = ARG(1);
    int requested_flags = ARG(2);
    int capacity = ARG(3);
    int error = ARG(4);
    struct sockaddr_in peer;
    memset(&peer, 0x55, sizeof(peer));
    socklen_t len = capacity;
    void *addr = capacity < 0 ? NULL : &peer;
    long fd = result(wali_syscall_accept4(source_fd, addr, addr ? &len : NULL, requested_flags));
    if (error) return fd != -error;
    CHECK(fd >= 0 && fd != LISTENER);
    if (addr) {
        CHECK(len == sizeof(peer));
        if (capacity >= 2) CHECK(peer.sin_family == AF_INET);
        if (capacity == sizeof(peer))
            CHECK(peer.sin_port && peer.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
        for (size_t i = capacity; i < sizeof(peer); i++) CHECK(((char *)&peer)[i] == 0x55);
    }
    CHECK(wali_syscall_fcntl(fd, F_GETFD, 0) == (requested_flags & SOCK_CLOEXEC ? FD_CLOEXEC : 0));
    long flags = wali_syscall_fcntl(fd, F_GETFL, 0);
    CHECK(flags >= 0 && !!(flags & O_NONBLOCK) == !!(requested_flags & SOCK_NONBLOCK));
    return 0;
}
#endif
