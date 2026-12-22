// args="domain type protocol error"
// CMD: args="1 1 0 0"           # stream (AF_UNIX, SOCK_STREAM)
// CMD: args="1 2 0 0"           # datagram (AF_UNIX, SOCK_DGRAM)
// CMD: args="1 5 0 0"           # packet (AF_UNIX, SOCK_SEQPACKET)
// CMD: args="1 2049 0 0"        # nonblock (AF_UNIX, SOCK_STREAM|SOCK_NONBLOCK)
// CMD: args="2 1 0 95"          # inet (AF_INET, SOCK_STREAM, EOPNOTSUPP)
// CMD: args="9999 1 0 97"       # bad_family (SOCK_STREAM, EAFNOSUPPORT)
// CMD: args="1 268435457 0 22"  # bad_flags (AF_UNIX, SOCK_STREAM|0x10000000, EINVAL)
// CMD: args="1 1 9999 93"       # protocol (AF_UNIX, SOCK_STREAM, EPROTONOSUPPORT)

#include "test_args.h"
#include <sys/socket.h>

#ifdef __wasm__
WALI_IMPORT("SYS_socketpair") long make_pair(int, int, int, int *);
#else
#define make_pair(...) syscall(SYS_socketpair, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int domain = ARG(1);
    int type = ARG(2);
    int protocol = ARG(3);
    int error = ARG(4);
    int pair[2] = {-1, -1};
    CHECK(result(make_pair(domain, type, protocol, pair)) == -error);
    if (error) return 0;
    CHECK(pair[0] >= 0 && pair[1] >= 0 && pair[0] != pair[1]);
    char buf[2];
    if (type & SOCK_NONBLOCK) {
        for (int i = 0; i < 2; i++) CHECK(result(wali_syscall_read(pair[i], buf, 1)) == -EAGAIN);
    }
    CHECK(wali_syscall_write(pair[0], "AB", 2) == 2);
    CHECK(wali_syscall_read(pair[1], buf, 1) == 1 && buf[0] == 'A');
    CHECK(wali_syscall_write(pair[0], "C", 1) == 1);
    CHECK(wali_syscall_read(pair[1], buf, 1) == 1);
    CHECK(buf[0] == ((type & ~SOCK_NONBLOCK) == SOCK_STREAM ? 'B' : 'C'));
    CHECK(wali_syscall_write(pair[1], "Z", 1) == 1);
    return wali_syscall_read(pair[0], buf, 1) != 1 || buf[0] != 'Z';
}
