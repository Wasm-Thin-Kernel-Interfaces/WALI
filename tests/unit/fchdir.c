// args="fd error"
// CMD: args="44 0"   # directory (DIR_FD)
// CMD: args="45 0"   # path_only (PATH_FD)
// CMD: args="50 0"   # deleted (DELETED_DIR)
// CMD: args="42 20"  # regular (FILE_FD, ENOTDIR)
// CMD: args="48 20"  # unlinked (REMOVED_FD, ENOTDIR)
// CMD: args="47 20"  # socket (SOCKET_FD, ENOTDIR)
// CMD: args="46 20"  # pipe (PIPE_FD, ENOTDIR)
// CMD: args="-1 9"   # invalid_fd (EBADF)

#include "fd_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_fchdir") long do_fchdir(int);
#else
#define do_fchdir(...) syscall(SYS_fchdir, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int fd = ARG(1);
    int error = ARG(2);
    char before[4096], after[4096];
    long n = wali_syscall_getcwd(before, sizeof(before));
    CHECK(n > 0 && n + 4 <= sizeof(before));
    CHECK(result(do_fchdir(fd)) == -error);
    if (fd == DELETED_DIR) return result(wali_syscall_getcwd(after, sizeof(after))) != -ENOENT;
    if (!error) memcpy(before + n - 1, "/dir", 5);
    CHECK(wali_syscall_getcwd(after, sizeof(after)) == n + (error ? 0 : 4));
    return strcmp(after, before) != 0;
}
#endif
