// setup="state"  args="fd events expected nfds timeout"
// CMD: setup="0" args="42 1 0 1 1"       # empty (EMPTY, READER, POLLIN)
// CMD: setup="1" args="42 1 1 1 0"       # readable (READY, READER, POLLIN)
// CMD: setup="0" args="43 4 4 1 0"       # writable (EMPTY, WRITER, POLLOUT)
// CMD: setup="1" args="42 4 0 1 0"       # masked (READY, READER, POLLOUT)
// CMD: setup="2" args="42 0 16 1 0"      # hangup (HANGUP, READER, POLLHUP)
// CMD: setup="3" args="42 1 17 1 0"      # buffered (BUFFERED, READER, POLLIN, POLLIN|POLLHUP)
// CMD: setup="0" args="44 0 8 1 0"       # broken (EMPTY, CLOSED_WRITER, POLLERR)
// CMD: setup="0" args="-1 1 0 1 0"       # ignored (EMPTY, POLLIN)
// CMD: setup="0" args="63 0 32 1 0"      # invalid (EMPTY, INVALID, POLLNVAL)
// CMD: setup="0" args="42 1 0 0 1"       # no_fds (EMPTY, READER, POLLIN)
// CMD: setup="1" args="42 1 1 2 0"       # duplicate (READY, READER, POLLIN)
// CMD: setup="1" args="42 1 1 1 -1"      # no_timeout (READY, READER, POLLIN)
// CMD: setup="0" args="42 1 -22 1 1000"  # bad_timeout (EMPTY, READER, POLLIN, -EINVAL)

#include "ready_fds.h"
#include <poll.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum state state = ARG(0);
    return setup_pipe(state);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_ppoll") long wait_fds(struct pollfd *, nfds_t, struct timespec *, void *, size_t);
#else
#define wait_fds(...) syscall(SYS_ppoll, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int source_fd = ARG(1);
    int arg_events = ARG(2);
    int expected = ARG(3);
    int nfds = ARG(4);
    int timeout = ARG(5);
    struct pollfd p[2] = {{source_fd, arg_events, -1}, {source_fd, arg_events, -1}};
    struct timespec ts = {0, timeout * 1000000L};
    long n = result(wait_fds(p, nfds, timeout < 0 ? NULL : &ts, NULL, 0));
    if (expected < 0) return n != expected;
    CHECK(n == (expected ? nfds : 0));
    for (int i = 0; i < 2; i++) {
        CHECK(p[i].fd == source_fd && p[i].events == arg_events);
        CHECK(p[i].revents == (i < nfds ? expected : -1));
    }
    return 0;
}
#endif
