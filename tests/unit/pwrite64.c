// setup="kind"  args="fd offset count expected"  cleanup="offset contents size"
// CMD: setup="write_only" args="42 0 2 2" cleanup="0 XY23456789 10"         # start
// CMD: setup="file_rw" args="42 2 2 2" cleanup="2 01XY456789 10"            # middle
// CMD: setup="file_rw" args="42 9 2 2" cleanup="9 012345678XY 11"           # extend
// CMD: setup="file_rw" args="42 12 2 2" cleanup="12 '0123456789\0\0XY' 14"  # hole
// CMD: setup="append" args="42 1 2 2" cleanup="1 0123456789XY 12"           # append
// CMD: setup="file_rw" args="42 50 0 0" cleanup="50 0123456789 10"          # zero_past
// CMD: setup="file_rw" args="42 -1 2 -22" cleanup="-1 0123456789 10"        # negative (-EINVAL)
// CMD: setup="read_only" args="42 0 1 -9" cleanup="0 0123456789 10"         # read_only (-EBADF)
// CMD: setup="pipe_writer" args="42 0 1 -29" cleanup="0 - 0"                # pipe (-ESPIPE)
// CMD: setup="bad_fd" args="-1 0 1 -9" cleanup="0 - 0"                      # invalid_fd (-EBADF)
// CMD: setup="file_rw" args="42 4294967298 2 2" cleanup="4294967298 XY 2"   # high_bits (LARGE_OFFSET)

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum fixture kind = io_kind(argv[0]);
    return setup_io(kind, 6);
}

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 3);
    long long offset = ARG(0);
    char *contents = optional_arg(argv[1]);
    size_t size = ARG(2);
    if (offset == LARGE_OFFSET) {
        char buf[3];
        int fd = open("data", O_RDONLY);
        CHECK(fd >= 0 && lseek(fd, 0, SEEK_END) == LARGE_OFFSET + 2);
        CHECK(pread(fd, buf, 3, LARGE_OFFSET - 1) == 3 && !memcmp(buf, "\0XY", 3));
        return close(fd);
    }
    if (!contents) return 0;
    CHECK(decode_bytes(contents) == size);
    return check_file("data", contents, size);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_pwrite64") long do_pwrite(int, const void *, size_t, long long);
#else
#define do_pwrite(...) syscall(SYS_pwrite64, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    long long offset = ARG(2);
    int count = ARG(3);
    int expected = ARG(4);
    return result(do_pwrite(fd, "XY", count, offset)) != expected;
}
#endif
