// setup="uid gid"  args="fd uid gid error"
// CMD: setup="-1 -1" args="42 -1 -1 0"  # read_only (FILE_FD, KEEP)
// CMD: setup="0 -1" args="42 0 -1 0"    # owner (FILE_FD, ROOT_ID, KEEP)
// CMD: setup="-1 0" args="42 -1 0 0"    # group (FILE_FD, KEEP, ROOT_ID)
// CMD: setup="-1 -1" args="43 -1 -1 0"  # directory (DIR_FD, KEEP)
// CMD: setup="-1 -1" args="45 -1 -1 0"  # unlinked (DELETED_FD, KEEP)
// CMD: setup="-1 -1" args="46 -1 -1 0"  # pipe (PIPE_FD, KEEP)
// CMD: setup="-1 -1" args="44 -1 -1 9"  # path_only (PATH_FD, KEEP, EBADF)
// CMD: setup="-1 -1" args="-1 -1 -1 9"  # invalid (KEEP, EBADF)

#include "ownership.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int uid = ARG(0);
    int gid = ARG(1);
    return setup_owner(uid, gid);
}

int test_cleanup(int argc, char **argv) {
    return check_owner();
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    int uid = ARG(2);
    int gid = ARG(3);
    int error = ARG(4);
    long r = result(wali_syscall_fchown(fd, uid, gid));
    return r != -expected_error(error);
}
#endif
