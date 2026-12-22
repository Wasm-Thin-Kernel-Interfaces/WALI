// args="fd error"
// CMD: args="42 0"   # dirty (FILE_FD)
// CMD: args="49 0"   # read_only (OTHER_FD)
// CMD: args="44 0"   # directory (DIR_FD)
// CMD: args="48 0"   # unlinked (REMOVED_FD)
// CMD: args="45 9"   # path_only (PATH_FD, EBADF)
// CMD: args="47 22"  # socket (SOCKET_FD, EINVAL)
// CMD: args="46 22"  # pipe (PIPE_FD, EINVAL)
// CMD: args="-1 9"   # invalid_fd (EBADF)

#include "fd_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_fdatasync") long do_fdatasync(int);
#else
#define do_fdatasync(...) syscall(SYS_fdatasync, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int fd = ARG(1);
    int error = ARG(2);
    return result(do_fdatasync(fd)) != -error;
}
#endif
