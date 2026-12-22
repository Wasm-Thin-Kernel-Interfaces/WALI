// args="fd path mode flags error"
// CMD: args="42 file 0 0 0"         # exists (DIR_FD, F_OK)
// CMD: args="42 file 6 0 0"         # read_write (DIR_FD, R_OK|W_OK)
// CMD: args="42 exec 1 0 0"         # execute (DIR_FD, X_OK)
// CMD: args="42 file 1 0 13"        # no_execute (DIR_FD, X_OK, EACCES)
// CMD: args="42 empty 1 0 0"        # search (DIR_FD, X_OK)
// CMD: args="42 link 4 0 0"         # follow (DIR_FD, R_OK)
// CMD: args="42 dangling 0 0 2"     # dangling (DIR_FD, F_OK, ENOENT)
// CMD: args="42 loop 0 0 40"        # loop (DIR_FD, F_OK, ELOOP)
// CMD: args="42 absent 0 0 2"       # missing (DIR_FD, F_OK, ENOENT)
// CMD: args="42 file/child 0 0 20"  # not_dir (DIR_FD, F_OK, ENOTDIR)
// CMD: args="42 file 8 0 22"        # invalid_mode (DIR_FD, EINVAL)
// CMD: args="-1 file 0 0 9"         # bad_fd (F_OK, EBADF)
// CMD: args="43 file 0 0 20"        # file_fd (FILE_FD, F_OK, ENOTDIR)
// CMD: args="-1 / 0 0 0"            # absolute (F_OK)
// CMD: args="-100 dir/file 0 0 0"   # cwd (AT_FDCWD, F_OK)
// CMD: args="42 file 4 512 0"       # effective (DIR_FD, R_OK, AT_EACCESS)
// CMD: args="42 dangling 0 256 0"   # nofollow (DIR_FD, F_OK, AT_SYMLINK_NOFOLLOW)
// CMD: args="43 '' 0 4096 0"        # empty_path (FILE_FD, F_OK, AT_EMPTY_PATH)
// CMD: args="42 file 0 -1 22"       # bad_flags (DIR_FD, F_OK, EINVAL)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_faccessat2") long do_faccessat2(int, const char *, int, int);
#else
#define do_faccessat2(...) syscall(SYS_faccessat2, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    const char *path = argv[2];
    int mode = ARG(3);
    int flags = ARG(4);
    int error = ARG(5);
    return result(do_faccessat2(fd, path, mode, flags)) != -error;
}
#endif
