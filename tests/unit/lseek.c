// setup="kind"  args="fd offset whence expected seekable"
// CMD: setup="read_only" args="42 5 0 5 1"                  # absolute (SEEK_SET)
// CMD: setup="file_rw" args="42 0 1 4 1"                    # current (SEEK_CUR)
// CMD: setup="file_rw" args="42 -4 1 0 1"                   # backward (SEEK_CUR)
// CMD: setup="file_rw" args="42 -5 1 -22 1"                 # before (SEEK_CUR, -EINVAL)
// CMD: setup="file_rw" args="42 -1 2 9 1"                   # tail (SEEK_END)
// CMD: setup="file_rw" args="42 50 2 60 1"                  # past_eof (SEEK_END)
// CMD: setup="file_rw" args="42 4294967298 0 4294967298 1"  # high_bits (LARGE_OFFSET, SEEK_SET)
// CMD: setup="sparse" args="42 -1 2 4294967300 1"           # large_end (SEEK_END, LARGE_OFFSET+2)
// CMD: setup="bad_fd" args="-1 0 0 -9 0"                    # invalid_fd (SEEK_SET, -EBADF)
// CMD: setup="pipe_data" args="42 0 1 -29 0"                # pipe (SEEK_CUR, -ESPIPE)
// CMD: setup="file_rw" args="42 0 -1 -22 1"                 # whence (-EINVAL)

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum fixture kind = io_kind(argv[0]);
    return setup_io(kind, 4);
}

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 1);
    enum fixture kind = io_kind(argv[0]);
    if (kind != FILE_RW && kind != READ_ONLY) return 0;
    return check_file("data", ORIGINAL, 10);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    long long offset = ARG(2);
    int whence = ARG(3);
    long long expected = ARG(4);
    int seekable = ARG(5);
    CHECK(result(wali_syscall_lseek(fd, offset, whence)) == expected);
    if (seekable)
        CHECK(wali_syscall_lseek(FD, 0, SEEK_CUR) == (expected < 0 ? 4 : expected));
    return 0;
}
#endif
