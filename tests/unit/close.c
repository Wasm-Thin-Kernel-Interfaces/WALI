// args="fd error"
// CMD: args="42 0"  # shared (FILE_FD)
// CMD: args="44 0"  # directory (DIR_FD)
// CMD: args="45 0"  # path_only (PATH_FD)
// CMD: args="48 0"  # unlinked (REMOVED_FD)
// CMD: args="47 0"  # socket (SOCKET_FD)
// CMD: args="46 0"  # pipe (PIPE_FD)
// CMD: args="51 9"  # unused (EMPTY_FD, EBADF)
// CMD: args="-1 9"  # negative (EBADF)

#include "fd_fixture.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int fd = ARG(1);
    int error = ARG(2);
    CHECK(result(wali_syscall_close(fd)) == -error);
    if (!error) CHECK(result(wali_syscall_close(fd)) == -EBADF);
    CHECK(wali_syscall_close(COPY_FD) == 0);
    return 0;
}
#endif
