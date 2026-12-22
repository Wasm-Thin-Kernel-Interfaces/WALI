// args="family type protocol error"
// CMD: args="2 2 17 0"          # udp (AF_INET, SOCK_DGRAM, IPPROTO_UDP)
// CMD: args="2 1 6 0"           # tcp (AF_INET, SOCK_STREAM, IPPROTO_TCP)
// CMD: args="1 1 0 0"           # local_stream (AF_UNIX, SOCK_STREAM)
// CMD: args="1 2 0 0"           # local_dgram (AF_UNIX, SOCK_DGRAM)
// CMD: args="1 5 0 0"           # seqpacket (AF_UNIX, SOCK_SEQPACKET)
// CMD: args="2 2 6 93"          # mismatch (AF_INET, SOCK_DGRAM, IPPROTO_TCP, EPROTONOSUPPORT)
// CMD: args="9999 1 0 97"       # bad_family (SOCK_STREAM, EAFNOSUPPORT)
// CMD: args="2 0 0 94"          # bad_type (AF_INET, ESOCKTNOSUPPORT)
// CMD: args="2 268435457 0 22"  # bad_flags (AF_INET, SOCK_STREAM|0x10000000, EINVAL)

#include "test_args.h"

#include <sys/socket.h>
#include <netinet/in.h>

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int family = ARG(1);
    int type = ARG(2);
    int protocol = ARG(3);
    int error = ARG(4);
    long fd = result(wali_syscall_socket(family, type, protocol));
    return error ? fd != -error : fd < 0;
}
#endif
