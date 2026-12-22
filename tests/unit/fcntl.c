// args="fd cmd arg expected"
// CMD: args="42 3 0 2"       # status (FD, F_GETFL, O_RDWR)
// CMD: args="42 4 1024 0"    # append (FD, F_SETFL, O_APPEND)
// CMD: args="42 4 2048 0"    # nonblocking (FD, F_SETFL, O_NONBLOCK)
// CMD: args="42 1 0 0"       # descriptor (FD, F_GETFD)
// CMD: args="42 2 1 0"       # close_exec (FD, F_SETFD, FD_CLOEXEC)
// CMD: args="42 0 50 50"     # dup_min (FD, F_DUPFD)
// CMD: args="42 0 42 43"     # dup_occupied (FD, F_DUPFD, FD+1)
// CMD: args="42 1030 50 50"  # dup_cloexec (FD, F_DUPFD_CLOEXEC)
// CMD: args="42 0 -1 -22"    # negative_min (FD, F_DUPFD, -EINVAL)
// CMD: args="42 -1 0 -22"    # invalid_cmd (FD, -EINVAL)
// CMD: args="-1 1 0 -9"      # invalid_fd (F_GETFD, -EBADF)

#define _GNU_SOURCE
#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    return setup_io(FILE_RW, 0);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int cmd = ARG(2);
    long arg = ARG(3);
    long want = ARG(4);
    long r = result(wali_syscall_fcntl(fd, cmd, arg));
    if (cmd == F_GETFL) return r < 0 || (r & O_ACCMODE) != want;
    CHECK(r == want);
    if (r < 0) return 0;
    if (cmd == F_SETFL) {
        long flags = wali_syscall_fcntl(FD, F_GETFL, 0);
        CHECK(flags >= 0 && (flags & (O_ACCMODE | O_APPEND | O_NONBLOCK)) == (O_RDWR | arg));
    }
    if (cmd == F_SETFD) CHECK(wali_syscall_fcntl(FD, F_GETFD, 0) == arg);
    if (cmd == F_DUPFD || cmd == F_DUPFD_CLOEXEC) {
        int expected = cmd == F_DUPFD_CLOEXEC ? FD_CLOEXEC : 0;
        CHECK(wali_syscall_fcntl(r, F_GETFD, 0) == expected);
        CHECK(wali_syscall_fcntl(FD, F_GETFD, 0) == 0);
    }
    return 0;
}
#endif
