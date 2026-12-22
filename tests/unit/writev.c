// setup="kind position"  args="fd count expected"  cleanup="contents"
// CMD: setup="write_only 0" args="42 1 2" cleanup="AB23456789"   # single
// CMD: setup="file_rw 2" args="42 3 5" cleanup="01ABCDE789"      # empty_entry
// CMD: setup="file_rw 8" args="42 3 5" cleanup="01234567ABCDE"   # split_eof
// CMD: setup="append 1" args="42 3 5" cleanup="0123456789ABCDE"  # append
// CMD: setup="file_rw 13" args="42 0 0" cleanup="0123456789"     # zero_count
// CMD: setup="read_only 0" args="42 3 -9" cleanup="0123456789"   # read_only (-EBADF)
// CMD: setup="bad_fd 0" args="-1 3 -9" cleanup="-"               # invalid_fd (-EBADF)
// CMD: setup="full 0" args="42 3 -28" cleanup="-"                # no_space (-ENOSPC)

#include "io_fixture.h"
#include <sys/uio.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    enum fixture kind = io_kind(argv[0]);
    int position = ARG(1);
    return setup_io(kind, position);
}

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 1);
    const char *contents = optional_arg(argv[0]);
    return contents ? check_file("data", contents, strlen(contents)) : 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_writev") long do_writev(int, const struct iovec *, int);
#else
#define do_writev(...) syscall(SYS_writev, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int count = ARG(2);
    int expected = ARG(3);
    struct iovec iov[] = {{"AB", 2}, {"skip", 0}, {"CDE", 3}};
    return result(do_writev(fd, count ? iov : NULL, count)) != expected;
}
#endif
