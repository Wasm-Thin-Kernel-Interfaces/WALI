// setup="uid gid"  args="fd path flags uid gid error"
// CMD: setup="0 -1" args="43 file 0 0 -1 0"          # relative (DIR_FD, ROOT_ID, KEEP)
// CMD: setup="-1 0" args="-100 dir/file 0 -1 0 0"    # cwd (AT_FDCWD, KEEP, ROOT_ID)
// CMD: setup="-1 -1" args="44 '' 4096 -1 -1 0"       # by_fd (PATH_FD, AT_EMPTY_PATH, KEEP)
// CMD: setup="-1 -1" args="42 '' 0 -1 -1 2"          # empty (FILE_FD, KEEP, ENOENT)
// CMD: setup="-1 -1" args="43 dangling 256 -1 -1 0"  # nofollow (DIR_FD, AT_SYMLINK_NOFOLLOW, KEEP)
// CMD: setup="-1 -1" args="43 dangling 0 -1 -1 2"    # follow (DIR_FD, KEEP, ENOENT)
// CMD: setup="-1 -1" args="42 file 0 -1 -1 20"       # bad_dir (FILE_FD, KEEP, ENOTDIR)
// CMD: setup="-1 -1" args="-1 file 0 -1 -1 9"        # invalid (KEEP, EBADF)
// CMD: setup="-1 -1" args="43 file -1 -1 -1 22"      # bad_flags (DIR_FD, KEEP, EINVAL)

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
    CHECK(test_init_args() == 0 && argc == 8);
    int fd = ARG(1);
    const char *path = argv[2];
    int flags = ARG(3);
    int uid = ARG(4);
    int gid = ARG(5);
    int error = ARG(6);
    long r = result(wali_syscall_fchownat(fd, path, uid, gid, flags));
    return r != -expected_error(error);
}
#endif
