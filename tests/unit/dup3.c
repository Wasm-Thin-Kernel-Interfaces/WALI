// args="src dst flags error"
// CMD: args="42 49 0 0"          # replace (FILE_FD, OTHER_FD)
// CMD: args="42 43 0 0"          # same_file (FILE_FD, COPY_FD)
// CMD: args="42 51 0 0"          # unused (FILE_FD, EMPTY_FD)
// CMD: args="-1 49 0 9"          # bad_source (OTHER_FD, EBADF)
// CMD: args="42 -1 0 9"          # bad_target (FILE_FD, EBADF)
// CMD: args="42 2147483647 0 9"  # high_target (FILE_FD, EBADF)
// CMD: args="42 42 0 22"         # same_fd (FILE_FD, EINVAL)
// CMD: args="42 49 524288 0"     # cloexec (FILE_FD, OTHER_FD, O_CLOEXEC)
// CMD: args="42 49 2048 22"      # bad_flags (FILE_FD, OTHER_FD, O_NONBLOCK, EINVAL)

#include "fd_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_dup3") long do_dup3(int, int, int);
#else
#define do_dup3(...) syscall(SYS_dup3, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int src = ARG(1);
    int dst = ARG(2);
    int flags = ARG(3);
    int error = ARG(4);
    CHECK(result(do_dup3(src, dst, flags)) ==
          (error ? -error : dst));
    if (error) {
        if (dst == OTHER_FD) CHECK(wali_syscall_lseek(OTHER_FD, 0, SEEK_CUR) == 0);
        return 0;
    }
    CHECK(wali_syscall_lseek(dst, 1, SEEK_CUR) == 3);
    CHECK(wali_syscall_lseek(FILE_FD, 0, SEEK_CUR) == 3);
    CHECK(wali_syscall_fcntl(dst, F_GETFD, 0) == (flags ? FD_CLOEXEC : 0));
    CHECK(wali_syscall_fcntl(FILE_FD, F_GETFD, 0) == 0);
    return 0;
}
#endif
