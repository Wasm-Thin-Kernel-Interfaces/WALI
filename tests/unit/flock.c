// setup="held"  args="fd operation error"
// CMD: setup="0" args="42 2 0"   # exclusive (FD, LOCK_EX)
// CMD: setup="1" args="42 1 0"   # shared (FD, LOCK_SH)
// CMD: setup="2" args="42 1 11"  # reader_busy (FD, LOCK_EX, LOCK_SH, EWOULDBLOCK)
// CMD: setup="1" args="42 2 11"  # writer_busy (FD, LOCK_SH, LOCK_EX, EWOULDBLOCK)
// CMD: setup="1" args="43 2 0"   # upgrade (OTHER, LOCK_SH, LOCK_EX)
// CMD: setup="2" args="43 1 0"   # downgrade (OTHER, LOCK_EX, LOCK_SH)
// CMD: setup="2" args="43 8 0"   # unlock (OTHER, LOCK_EX, LOCK_UN)
// CMD: setup="0" args="-1 2 9"   # invalid_fd (LOCK_EX, EBADF)
// CMD: setup="0" args="42 0 22"  # no_operation (FD, EINVAL)

#include "io_fixture.h"
#include <sys/file.h>

enum { OTHER = FD + 1 };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int held = ARG(0);
    CHECK(setup_io(FILE_RW, 0) == 0);
    CHECK(inherit_fd(open("data", O_RDWR), OTHER) == 0);
    return held ? flock(OTHER, held | LOCK_NB) : 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_flock") long do_flock(int, int);
#else
#define do_flock(...) syscall(SYS_flock, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int operation = ARG(2);
    int error = ARG(3);
    CHECK(result(do_flock(fd, operation | LOCK_NB)) == -error);
    if (error) return 0;
    int probe = fd == FD ? OTHER : FD;
    CHECK(result(do_flock(probe, LOCK_SH | LOCK_NB)) ==
          (operation == LOCK_EX ? -EWOULDBLOCK : 0));
    CHECK(result(do_flock(probe, LOCK_EX | LOCK_NB)) ==
          (operation == LOCK_UN ? 0 : -EWOULDBLOCK));
    return 0;
}
#endif
