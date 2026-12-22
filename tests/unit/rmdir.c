// args="path error"  cleanup="error removed"
// CMD: args="dir/absent 2" cleanup="2 -"          # missing (ENOENT)
// CMD: args="dir/file/child 20" cleanup="20 -"    # not_dir (ENOTDIR)
// CMD: args="dir/loop/child 40" cleanup="40 -"    # loop_parent (ELOOP)
// CMD: args="dir/empty 0" cleanup="0 dir/empty"   # empty
// CMD: args="dir/. 22" cleanup="22 -"             # dot (EINVAL)
// CMD: args="dir/file 20" cleanup="20 -"          # regular (ENOTDIR)
// CMD: args="dir/subdir 20" cleanup="20 -"        # symlink (ENOTDIR)
// CMD: args="dir/empty/ 0" cleanup="0 dir/empty"  # trailing
// CMD: args="dir 39" cleanup="39 -"               # nonempty (ENOTEMPTY)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 2);
    int error = ARG(0);
    const char *removed = optional_arg(argv[1]);
    if (removed) CHECK(missing(removed));
    if (error) {
        struct stat st;
        CHECK(lstat("dir/empty", &st) == 0 && S_ISDIR(st.st_mode));
        CHECK(same_node("dir/file", "dir/hard") && has_target("dir/subdir", "empty"));
    }
    CHECK(check_file("dir/hard", DATA, 4) == 0);
    struct stat st;
    CHECK(stat("dir/hard", &st) == 0);
    return st.st_nlink != (removed && !strcmp(removed, "dir/file") ? 1 : 2);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    const char *path = argv[1];
    int error = ARG(2);
    return result(wali_syscall_rmdir(path)) != -error;
}
#endif
