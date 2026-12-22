// setup="kind"  args="fd length error"  cleanup="kind length error"
// CMD: setup="write_only" args="42 3 0" cleanup="write_only 3 0"              # shrink
// CMD: setup="file_rw" args="42 0 0" cleanup="file_rw 0 0"                    # clear
// CMD: setup="file_rw" args="42 14 0" cleanup="file_rw 14 0"                  # extend
// CMD: setup="file_rw" args="42 10 0" cleanup="file_rw 10 0"                  # same_size
// CMD: setup="file_rw" args="42 4294967298 0" cleanup="file_rw 4294967298 0"  # high_bits (LARGE_OFFSET)
// CMD: setup="file_rw" args="42 -1 22" cleanup="file_rw -1 22"                # negative (EINVAL)
// CMD: setup="read_only" args="42 1 22" cleanup="read_only 1 22"              # read_only (EINVAL)
// CMD: setup="pipe_writer" args="42 1 22" cleanup="pipe_writer 1 22"          # pipe (EINVAL)
// CMD: setup="bad_fd" args="-1 1 9" cleanup="bad_fd 1 9"                      # invalid_fd (EBADF)

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum fixture kind = io_kind(argv[0]);
    return setup_io(kind, 6);
}

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 3);
    enum fixture kind = io_kind(argv[0]);
    long long length = ARG(1);
    int error = ARG(2);
    if (kind == BAD_FD || kind == PIPE_WRITER) return 0;
    off_t size = error ? 10 : length;
    char expected[14] = ORIGINAL;
    if (size <= sizeof(expected)) return check_file("data", expected, size);
    int fd = open("data", O_RDONLY);
    char last = 1;
    CHECK(fd >= 0 && lseek(fd, 0, SEEK_END) == size);
    CHECK(pread(fd, &last, 1, size - 1) == 1 && last == 0);
    return close(fd);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_ftruncate") long do_truncate(int, long long);
#else
#define do_truncate(...) syscall(SYS_ftruncate, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    long long length = ARG(2);
    int error = ARG(3);
    return result(do_truncate(fd, length)) != -error;
}
#endif
