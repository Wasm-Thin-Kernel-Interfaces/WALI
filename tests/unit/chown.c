// setup="uid gid"  args="path uid gid error"
// CMD: setup="-1 -1" args="dir/file -1 -1 0"      # keep (KEEP)
// CMD: setup="0 -1" args="dir/file 0 -1 0"        # owner (ROOT_ID, KEEP)
// CMD: setup="-1 0" args="dir/file -1 0 0"        # group (KEEP, ROOT_ID)
// CMD: setup="0 0" args="hard 0 0 0"              # hard_link (ROOT_ID)
// CMD: setup="0 -1" args="dir/link 0 -1 0"        # follow (ROOT_ID, KEEP)
// CMD: setup="-1 -1" args="dir/dangling -1 -1 2"  # dangling (KEEP, ENOENT)
// CMD: setup="-1 -1" args="dir/loop -1 -1 40"     # loop (KEEP, ELOOP)
// CMD: setup="-1 -1" args="dir/file/x -1 -1 20"   # component (KEEP, ENOTDIR)
// CMD: setup="-1 -1" args="'' -1 -1 2"            # empty (KEEP, ENOENT)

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
    const char *path = argv[1];
    int uid = ARG(2);
    int gid = ARG(3);
    int error = ARG(4);
    long r = result(wali_syscall_chown(path, uid, gid));
    return r != -expected_error(error);
}
#endif
