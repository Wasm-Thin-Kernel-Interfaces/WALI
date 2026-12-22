// args="fd path mode error"
// CMD: args="42 file 0 0"         # exists (DIR_FD, F_OK)
// CMD: args="42 file 6 0"         # read_write (DIR_FD, R_OK|W_OK)
// CMD: args="42 exec 1 0"         # execute (DIR_FD, X_OK)
// CMD: args="42 file 1 13"        # no_execute (DIR_FD, X_OK, EACCES)
// CMD: args="42 empty 1 0"        # search (DIR_FD, X_OK)
// CMD: args="42 link 4 0"         # follow (DIR_FD, R_OK)
// CMD: args="42 dangling 0 2"     # dangling (DIR_FD, F_OK, ENOENT)
// CMD: args="42 loop 0 40"        # loop (DIR_FD, F_OK, ELOOP)
// CMD: args="42 absent 0 2"       # missing (DIR_FD, F_OK, ENOENT)
// CMD: args="42 file/child 0 20"  # not_dir (DIR_FD, F_OK, ENOTDIR)
// CMD: args="42 file 8 22"        # invalid_mode (DIR_FD, EINVAL)
// CMD: args="-1 file 0 9"         # bad_fd (F_OK, EBADF)
// CMD: args="43 file 0 20"        # file_fd (FILE_FD, F_OK, ENOTDIR)
// CMD: args="-1 / 0 0"            # absolute (F_OK)
// CMD: args="-100 dir/file 0 0"   # cwd (AT_FDCWD, F_OK)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_faccessat") long do_faccessat(int, const char *, int, int);
#else
#define do_faccessat(...) syscall(SYS_faccessat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    const char *path = argv[2];
    int mode = ARG(3);
    int error = ARG(4);
    return result(do_faccessat(fd, path, mode, 0)) != -error;
}
#endif
