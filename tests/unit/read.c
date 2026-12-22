// setup="kind position"  args="fd count expected bytes"
// CMD: setup="read_only 0" args="42 10 10 0123456789"  # exact
// CMD: setup="file_rw 3" args="42 3 3 345"             # offset
// CMD: setup="file_rw 8" args="42 5 2 89"              # short_eof
// CMD: setup="file_rw 10" args="42 2 0 ''"             # at_eof
// CMD: setup="file_rw 4" args="42 0 0 ''"              # zero_count
// CMD: setup="write_only 0" args="42 1 -9 ''"          # write_only (-EBADF)
// CMD: setup="bad_fd 0" args="-1 1 -9 ''"              # invalid_fd (-EBADF)
// CMD: setup="directory 0" args="42 1 -21 ''"          # directory (-EISDIR)
// CMD: setup="pipe_empty 0" args="42 4 -11 ''"         # would_block (-EAGAIN)
// CMD: setup="pipe_eof 0" args="42 4 0 ''"             # pipe_closed
// CMD: setup="pipe_data 0" args="42 8 3 abc"           # pipe_short

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    enum fixture kind = io_kind(argv[0]);
    int position = ARG(1);
    return setup_io(kind, position);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int count = ARG(2);
    int want = ARG(3);
    const char *bytes = argv[4];
    char buf[16] = "###############";
    char expected[16] = "###############";
    size_t length = strlen(bytes);
    CHECK(length < sizeof(expected) && length == (want > 0 ? (size_t)want : 0));
    memcpy(expected + 1, bytes, length);
    CHECK(result(wali_syscall_read(fd, buf + 1, count)) == want);
    return memcmp(buf, expected, sizeof(buf)) != 0;
}
#endif
