// args="path mode error"
// CMD: args="dir/file 0 0"         # exists (F_OK)
// CMD: args="dir/file 6 0"         # read_write (R_OK|W_OK)
// CMD: args="dir/exec 1 0"         # execute (X_OK)
// CMD: args="dir/file 1 13"        # no_execute (X_OK, EACCES)
// CMD: args="dir/empty 1 0"        # search (X_OK)
// CMD: args="dir/link 4 0"         # follow (R_OK)
// CMD: args="dir/dangling 0 2"     # dangling (F_OK, ENOENT)
// CMD: args="dir/loop 0 40"        # loop (F_OK, ELOOP)
// CMD: args="dir/absent 0 2"       # missing (F_OK, ENOENT)
// CMD: args="dir/file/child 0 20"  # not_dir (F_OK, ENOTDIR)
// CMD: args="dir/file 8 22"        # invalid_mode (EINVAL)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *path = argv[1];
    int mode = ARG(2);
    int error = ARG(3);
    return result(wali_syscall_access(path, mode)) != -error;
}
#endif
