// setup="kind position"  args="fd count expected bytes"
// CMD: setup="read_only 0" args="42 1 3 '#012########'"     # single
// CMD: setup="file_rw 1" args="42 3 7 '#123##4567##'"       # empty_entry
// CMD: setup="file_rw 5" args="42 3 5 '#567##89####'"       # split_eof
// CMD: setup="file_rw 8" args="42 3 2 '#89#########'"       # first_short
// CMD: setup="file_rw 0" args="42 0 0 '############'"       # zero_count
// CMD: setup="pipe_empty 0" args="42 3 -11 '############'"  # would_block (-EAGAIN)
// CMD: setup="pipe_data 0" args="42 3 3 '#abc########'"     # pipe
// CMD: setup="bad_fd 0" args="-1 3 -9 '############'"       # invalid_fd (-EBADF)
// CMD: setup="write_only 0" args="42 3 -9 '############'"   # write_only (-EBADF)
// CMD: setup="directory 0" args="42 3 -21 '############'"   # directory (-EISDIR)

#include "io_fixture.h"
#include <sys/uio.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    enum fixture kind = io_kind(argv[0]);
    int position = ARG(1);
    return setup_io(kind, position);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_readv") long do_readv(int, const struct iovec *, int);
#else
#define do_readv(...) syscall(SYS_readv, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int count = ARG(2);
    int expected = ARG(3);
    const char *bytes = argv[4];
    char buf[] = "############";
    CHECK(strlen(bytes) == sizeof(buf) - 1);
    struct iovec iov[] = {{buf + 1, 3}, {buf + 4, 0}, {buf + 6, 4}};
    CHECK(result(do_readv(fd, count ? iov : NULL, count)) == expected);
    return memcmp(buf, bytes, sizeof(buf)) != 0;
}
#endif
