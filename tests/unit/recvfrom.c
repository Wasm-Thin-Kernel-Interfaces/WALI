// setup="sent"  args="fd size flags address_size expected"
// CMD: setup="5" args="43 8 0 16 5"    # source (UDP)
// CMD: setup="5" args="43 8 0 2 5"     # short_addr (UDP)
// CMD: setup="5" args="43 8 2 0 5"     # peek (UDP, MSG_PEEK)
// CMD: setup="5" args="43 2 0 0 2"     # truncate (UDP)
// CMD: setup="5" args="43 2 32 0 5"    # full_length (UDP, MSG_TRUNC)
// CMD: setup="5" args="43 0 0 0 0"     # zero_buffer (UDP)
// CMD: setup="0" args="43 8 0 0 0"     # empty_packet (UDP)
// CMD: setup="-1" args="43 8 0 0 -11"  # would_block (UDP, -EAGAIN)
// CMD: setup="-1" args="45 8 0 0 -88"  # regular (REGULAR, -ENOTSOCK)
// CMD: setup="-1" args="-1 8 0 0 -9"   # invalid_fd (-EBADF)

#include "socket_fixture.h"

#ifdef __wasm__
WALI_IMPORT("SYS_recvfrom") long receive(int, void *, size_t, int, void *, socklen_t *);
#else
#define receive recvfrom
#endif

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int sent = ARG(0);
    CHECK(setup_sockets() == 0);
    if (sent < 0) return 0;
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t len = sizeof(addr);
    CHECK(!bind(UDP, (void *)&addr, len) && !getsockname(UDP, (void *)&addr, &len));
    int sender = socket(AF_INET, SOCK_DGRAM, 0);
    CHECK(sender >= 0 && sendto(sender, "A\0BCD", sent, 0, (void *)&addr, len) == sent);
    return close(sender);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    int size = ARG(2);
    int flags = ARG(3);
    int address_size = ARG(4);
    int want = ARG(5);
    struct sockaddr_in addr;
    memset(&addr, 0x55, sizeof(addr));
    socklen_t len = address_size;
    char buf[] = "########", expected[] = "########";
    long n = result(receive(fd, buf, size, flags | MSG_DONTWAIT,
                            len ? &addr : NULL, len ? &len : NULL));
    CHECK(n == want);
    if (n > 0) memcpy(expected, "A\0BCD", n < size ? n : size);
    CHECK(!memcmp(buf, expected, sizeof(buf)));
    if (address_size) {
        CHECK(len == sizeof(addr) && addr.sin_family == AF_INET);
        if (address_size == 2) CHECK(addr.sin_port == 0x5555);
        else CHECK(addr.sin_port && addr.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
    }
    if (n >= 0) {
        memset(buf, 0, sizeof(buf));
        long next = result(receive(UDP, buf, 8, MSG_DONTWAIT, NULL, NULL));
        if (flags & MSG_PEEK) CHECK(next == 5 && !memcmp(buf, "A\0BCD", 5));
        else CHECK(next == -EAGAIN);
    }
    return 0;
}
#endif
