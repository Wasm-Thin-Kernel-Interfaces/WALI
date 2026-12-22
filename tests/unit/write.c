// setup="kind position"  args="fd count expected"  cleanup="contents size"
// CMD: setup="write_only 0" args="42 2 2" cleanup="AB23456789 10"       # prefix
// CMD: setup="file_rw 3" args="42 4 4" cleanup="'012AB\0D789' 10"       # binary
// CMD: setup="file_rw 9" args="42 2 2" cleanup="012345678AB 11"         # extend
// CMD: setup="append 2" args="42 2 2" cleanup="0123456789AB 12"         # append
// CMD: setup="file_rw 12" args="42 1 1" cleanup="'0123456789\0\0A' 13"  # hole
// CMD: setup="file_rw 15" args="42 0 0" cleanup="0123456789 10"         # zero_past
// CMD: setup="read_only 0" args="42 1 -9" cleanup="0123456789 10"       # read_only (-EBADF)
// CMD: setup="bad_fd 0" args="-1 1 -9" cleanup="- 0"                    # invalid_fd (-EBADF)
// CMD: setup="full 0" args="42 2 -28" cleanup="- 0"                     # no_space (-ENOSPC)

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    enum fixture kind = io_kind(argv[0]);
    int position = ARG(1);
    return setup_io(kind, position);
}

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 2);
    char *contents = optional_arg(argv[0]);
    size_t size = ARG(1);
    if (!contents) return 0;
    CHECK(decode_bytes(contents) == size);
    return check_file("data", contents, size);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int count = ARG(2);
    int expected = ARG(3);
    return result(wali_syscall_write(fd, "AB\0D", count)) != expected;
}
#endif
