// setup="state"  args="state read_fd write_fd nfds timeout expected"
// CMD: setup="0" args="0 42 -1 43 1 0"    # empty (EMPTY, READER, READER+1)
// CMD: setup="1" args="1 42 -1 43 0 1"    # readable (READY, READER, READER+1)
// CMD: setup="0" args="0 -1 43 44 0 1"    # writable (EMPTY, WRITER, WRITER+1)
// CMD: setup="1" args="1 42 43 44 0 2"    # both (READY, READER, WRITER, WRITER+1)
// CMD: setup="0" args="0 42 43 44 0 1"    # filter (EMPTY, READER, WRITER, WRITER+1)
// CMD: setup="2" args="2 42 -1 43 0 1"    # eof (HANGUP, READER, READER+1)
// CMD: setup="1" args="1 42 -1 43 -1 1"   # no_timeout (READY, READER, READER+1)
// CMD: setup="0" args="0 -1 -1 0 1 0"     # no_fds (EMPTY)
// CMD: setup="0" args="0 63 -1 64 0 -9"   # invalid (EMPTY, INVALID, INVALID+1, -EBADF)
// CMD: setup="0" args="0 -1 -1 -1 0 -22"  # negative (EMPTY, -EINVAL)

#include "ready_fds.h"
#include <sys/select.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum state state = ARG(0);
    return setup_pipe(state);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_pselect6") long wait_fds(int, fd_set *, fd_set *, fd_set *, struct timespec *, void *);
#else
#define wait_fds(...) syscall(SYS_pselect6, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    enum state state = ARG(1);
    int read_fd = ARG(2);
    int write_fd = ARG(3);
    int nfds = ARG(4);
    int timeout = ARG(5);
    int expected = ARG(6);
    fd_set readers, writers;
    FD_ZERO(&readers);
    FD_ZERO(&writers);
    if (read_fd >= 0) FD_SET(read_fd, &readers);
    if (write_fd >= 0) FD_SET(write_fd, &writers);
    struct timespec ts = {0, timeout * 1000000L};
    CHECK(result(wait_fds(nfds, &readers, &writers, NULL, timeout < 0 ? NULL : &ts, NULL)) == expected);
    if (expected < 0) return 0;
    CHECK(!!FD_ISSET(READER, &readers) == (read_fd == READER && state != EMPTY));
    CHECK(!!FD_ISSET(WRITER, &writers) == (write_fd == WRITER));
    return 0;
}
#endif
