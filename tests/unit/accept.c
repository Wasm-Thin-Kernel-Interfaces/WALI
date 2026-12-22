// setup="fd error"  args="fd capacity error"
// CMD: setup="46 0" args="46 16 0"    # peer (LISTENER)
// CMD: setup="46 0" args="46 -1 0"    # null_address (LISTENER)
// CMD: setup="46 0" args="46 2 0"     # truncate (LISTENER)
// CMD: setup="46 0" args="46 0 0"     # length_only (LISTENER)
// CMD: setup="46 11" args="46 16 11"  # would_block (LISTENER, EAGAIN)
// CMD: setup="42 22" args="42 16 22"  # not_listening (TCP, EINVAL)
// CMD: setup="43 95" args="43 16 95"  # datagram (UDP, EOPNOTSUPP)
// CMD: setup="45 88" args="45 16 88"  # regular (REGULAR, ENOTSOCK)
// CMD: setup="-1 9" args="-1 16 9"    # invalid_fd (EBADF)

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
    CHECK(test_init_args() == 0 && argc == 4);
    int source_fd = ARG(1);
    int capacity = ARG(2);
    int error = ARG(3);
    struct sockaddr_in peer;
    memset(&peer, 0x55, sizeof(peer));
    socklen_t len = capacity;
    void *addr = capacity < 0 ? NULL : &peer;
    long fd = result(wali_syscall_accept(source_fd, addr, addr ? &len : NULL));
    if (error) return fd != -error;
    CHECK(fd >= 0 && fd != LISTENER);
    if (addr) {
        CHECK(len == sizeof(peer));
        if (capacity >= 2) CHECK(peer.sin_family == AF_INET);
        if (capacity == sizeof(peer))
            CHECK(peer.sin_port && peer.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
        for (size_t i = capacity; i < sizeof(peer); i++) CHECK(((char *)&peer)[i] == 0x55);
    }
    return 0;
}
#endif
