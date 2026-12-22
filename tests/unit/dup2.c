// args="src dst error"
// CMD: args="42 49 0"          # replace (FILE_FD, OTHER_FD)
// CMD: args="42 43 0"          # same_file (FILE_FD, COPY_FD)
// CMD: args="42 51 0"          # unused (FILE_FD, EMPTY_FD)
// CMD: args="-1 49 9"          # bad_source (OTHER_FD, EBADF)
// CMD: args="42 -1 9"          # bad_target (FILE_FD, EBADF)
// CMD: args="42 2147483647 9"  # high_target (FILE_FD, EBADF)
// CMD: args="42 42 0"          # same_fd (FILE_FD)
// CMD: args="51 51 9"          # closed_self (EMPTY_FD, EBADF)

#include "fd_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_dup2") long do_dup2(int, int);
#else
#define do_dup2 dup2
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int src = ARG(1);
    int dst = ARG(2);
    int error = ARG(3);
    CHECK(result(do_dup2(src, dst)) ==
          (error ? -error : dst));
    if (error) {
        if (dst == OTHER_FD) CHECK(wali_syscall_lseek(OTHER_FD, 0, SEEK_CUR) == 0);
        return 0;
    }
    CHECK(wali_syscall_lseek(dst, 1, SEEK_CUR) == 3);
    CHECK(wali_syscall_lseek(FILE_FD, 0, SEEK_CUR) == 3);
    return 0;
}
#endif
