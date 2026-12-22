// args="path error"  cleanup="error removed"
// CMD: args="dir/absent 2" cleanup="2 -"               # missing (ENOENT)
// CMD: args="dir/file/child 20" cleanup="20 -"         # not_dir (ENOTDIR)
// CMD: args="dir/loop/child 40" cleanup="40 -"         # loop_parent (ELOOP)
// CMD: args="dir/file 0" cleanup="0 dir/file"          # regular
// CMD: args="dir/dangling 0" cleanup="0 dir/dangling"  # dangling
// CMD: args="dir/link 0" cleanup="0 dir/link"          # symlink
// CMD: args="dir/loop 0" cleanup="0 dir/loop"          # self_loop
// CMD: args="dir/fifo 0" cleanup="0 dir/fifo"          # fifo
// CMD: args="dir/empty 21" cleanup="21 -"              # directory (EISDIR)
// CMD: args="dir/file/ 20" cleanup="20 -"              # slash (ENOTDIR)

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
    return result(wali_syscall_unlink(path)) != -error;
}
#endif
