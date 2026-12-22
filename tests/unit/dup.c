// args="fd expected"
// CMD: args="42 1026"     # append (FILE_FD, O_RDWR|O_APPEND)
// CMD: args="49 0"        # readonly (OTHER_FD, O_RDONLY)
// CMD: args="44 65536"    # directory (DIR_FD, O_DIRECTORY)
// CMD: args="45 2097152"  # path_only (PATH_FD, O_PATH)
// CMD: args="48 2"        # unlinked (REMOVED_FD, O_RDWR)
// CMD: args="47 2"        # socket (SOCKET_FD, O_RDWR)
// CMD: args="46 0"        # pipe (PIPE_FD, O_RDONLY)
// CMD: args="-1 -9"       # invalid_fd (-EBADF)

#include "fd_fixture.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int source_fd = ARG(1);
    int expected = ARG(2);
    long fd = result(wali_syscall_dup(source_fd));
    if (expected < 0) return fd != expected;
    CHECK(fd >= 0 && fd != source_fd);
    long flags = wali_syscall_fcntl(fd, F_GETFL, 0);
    CHECK(flags >= 0 && (flags & (O_ACCMODE | O_APPEND | O_DIRECTORY | O_PATH)) == open_flags(expected));
    if (source_fd == FILE_FD) {
        CHECK(wali_syscall_fcntl(fd, F_SETFL, O_NONBLOCK) == 0);
        CHECK((wali_syscall_fcntl(FILE_FD, F_GETFL, 0) & (O_NONBLOCK | O_APPEND)) == O_NONBLOCK);
    }
    return 0;
}
#endif
