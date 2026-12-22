// setup="state flags"  args="fd flags capacity mask_size expected"
// CMD: setup="0 1" args="46 1 1 0 0"                    # idle (POLLER, EMPTY, EPOLLIN)
// CMD: setup="1 1" args="46 1 1 0 1"                    # readable (POLLER, READY, EPOLLIN)
// CMD: setup="1 4" args="46 4 1 0 0"                    # filtered (POLLER, READY, EPOLLOUT)
// CMD: setup="2 0" args="46 0 1 0 16"                   # hangup (POLLER, HANGUP, EPOLLHUP)
// CMD: setup="3 1" args="46 1 1 0 17"                   # buffered (POLLER, BUFFERED, EPOLLIN, EPOLLIN|EPOLLHUP)
// CMD: setup="1 1073741825" args="46 1073741825 1 8 1"  # oneshot (POLLER, READY, EPOLLIN|EPOLLONESHOT, EPOLLIN)
// CMD: setup="0 1" args="46 1 1 4 -22"                  # short_mask (POLLER, EMPTY, EPOLLIN, -EINVAL)
// CMD: setup="0 1" args="46 1 0 0 -22"                  # no_capacity (POLLER, EMPTY, EPOLLIN, -EINVAL)
// CMD: setup="0 1" args="42 1 1 0 -22"                  # not_epoll (READER, EMPTY, EPOLLIN, -EINVAL)
// CMD: setup="0 1" args="-1 1 1 0 -9"                   # invalid_fd (EMPTY, EPOLLIN, -EBADF)

#include "ready_fds.h"
#include <sys/epoll.h>

enum { POLLER = 46 };
#define COOKIE UINT64_C(0x89abcdef12345678)
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int state = ARG(0);
    int flags = ARG(1);
    CHECK(setup_pipe(state) == 0);
    CHECK(inherit_fd(epoll_create1(0), POLLER) == 0);
    struct epoll_event ev = {.events = flags, .data.u64 = COOKIE};
    return epoll_ctl(POLLER, EPOLL_CTL_ADD, READER, &ev);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_epoll_pwait") long wait_event(int, struct epoll_event *, int, int, void *, int);
#else
#define wait_event(...) syscall(SYS_epoll_pwait, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    int flags = ARG(2);
    int capacity = ARG(3);
    int mask_size = ARG(4);
    int expected = ARG(5);
    struct epoll_event ev = {.events = 123, .data.u64 = 456};
    uint64_t mask = 0;
    long r = result(wait_event(fd, &ev, capacity, 0, mask_size ? &mask : NULL, mask_size));
    if (expected <= 0) {
        CHECK(r == expected);
        return ev.events != 123 || ev.data.u64 != 456;
    }
    CHECK(r == 1 && ev.events == expected && ev.data.u64 == COOKIE);
    // The byte is still queued. Only a one-shot watch should become idle.
    return wait_event(POLLER, &ev, 1, 0, NULL, 0) != !(flags & EPOLLONESHOT);
}
#endif
