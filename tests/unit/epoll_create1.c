// args="flags expected"
// CMD: args="0 0"         # defaults
// CMD: args="524288 1"    # cloexec (EPOLL_CLOEXEC, FD_CLOEXEC)
// CMD: args="2048 -22"    # nonblocking (O_NONBLOCK, -EINVAL)
// CMD: args="526336 -22"  # mixed (EPOLL_CLOEXEC|O_NONBLOCK, -EINVAL)
// CMD: args="1 -22"       # legacy_size (-EINVAL)

#include "test_args.h"
#include <sys/epoll.h>

#ifdef __wasm__
WALI_IMPORT("SYS_epoll_create1") long create(int);
#else
#define create(flags) syscall(SYS_epoll_create1, flags)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int flags = ARG(1);
    int expected = ARG(2);
    long fd = result(create(flags));
    if (expected < 0) return fd != expected;
    CHECK(fd >= 0);
    return wali_syscall_fcntl(fd, F_GETFD, 0) != expected;
}
