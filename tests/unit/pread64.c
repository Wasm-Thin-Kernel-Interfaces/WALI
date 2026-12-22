// setup="kind"  args="fd offset count expected bytes"
// CMD: setup="read_only" args="42 0 10 10 0123456789"    # start
// CMD: setup="file_rw" args="42 2 3 3 234"               # middle
// CMD: setup="file_rw" args="42 9 4 1 9"                 # short_eof
// CMD: setup="file_rw" args="42 100 4 0 ''"              # past_eof
// CMD: setup="file_rw" args="42 2 0 0 ''"                # zero_count
// CMD: setup="file_rw" args="42 -1 2 -22 ''"             # negative (-EINVAL)
// CMD: setup="pipe_data" args="42 0 1 -29 ''"            # pipe (-ESPIPE)
// CMD: setup="directory" args="42 0 1 -21 ''"            # directory (-EISDIR)
// CMD: setup="bad_fd" args="-1 0 1 -9 ''"                # invalid_fd (-EBADF)
// CMD: setup="write_only" args="42 0 1 -9 ''"            # write_only (-EBADF)
// CMD: setup="sparse" args="42 4294967298 4 3 XYZ"       # high_bits (LARGE_OFFSET)
// CMD: setup="sparse" args="42 4294967296 4 4 '\0\0XY'"  # hole (LARGE_OFFSET-2)

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum fixture kind = io_kind(argv[0]);
    return setup_io(kind, 6);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_pread64") long do_pread(int, void *, size_t, long long);
#else
#define do_pread(...) syscall(SYS_pread64, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    long long offset = ARG(2);
    int count = ARG(3);
    int want = ARG(4);
    char *bytes = argv[5];
    char buf[16] = "###############";
    char expected[16] = "###############";
    size_t length = decode_bytes(bytes);
    CHECK(length == (want > 0 ? (size_t)want : 0) && length < sizeof(expected));
    memcpy(expected + 1, bytes, length);
    CHECK(result(do_pread(fd, buf + 1, count, offset)) == want);
    return memcmp(buf, expected, sizeof(buf)) != 0;
}
#endif
