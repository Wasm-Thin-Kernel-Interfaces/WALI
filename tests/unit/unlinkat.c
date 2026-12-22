// args="fd flags path error"  cleanup="error removed"
// CMD: args="42 0 absent 2" cleanup="2 -"               # missing (DIR_FD, ENOENT)
// CMD: args="42 0 file/child 20" cleanup="20 -"         # not_dir (DIR_FD, ENOTDIR)
// CMD: args="42 0 loop/child 40" cleanup="40 -"         # loop_parent (DIR_FD, ELOOP)
// CMD: args="42 0 file 0" cleanup="0 dir/file"          # regular (DIR_FD)
// CMD: args="42 0 dangling 0" cleanup="0 dir/dangling"  # dangling (DIR_FD)
// CMD: args="42 0 link 0" cleanup="0 dir/link"          # symlink (DIR_FD)
// CMD: args="42 0 loop 0" cleanup="0 dir/loop"          # self_loop (DIR_FD)
// CMD: args="42 0 fifo 0" cleanup="0 dir/fifo"          # fifo (DIR_FD)
// CMD: args="42 0 empty 21" cleanup="21 -"              # directory (DIR_FD, EISDIR)
// CMD: args="42 0 file/ 20" cleanup="20 -"              # slash (DIR_FD, ENOTDIR)
// CMD: args="42 512 empty 0" cleanup="0 dir/empty"      # remove_dir (DIR_FD, AT_REMOVEDIR)
// CMD: args="42 512 file 20" cleanup="20 -"             # remove_file (DIR_FD, AT_REMOVEDIR, ENOTDIR)
// CMD: args="-100 512 dir 39" cleanup="39 -"            # nonempty (AT_FDCWD, AT_REMOVEDIR, ENOTEMPTY)
// CMD: args="42 -1 file 22" cleanup="22 -"              # bad_flags (DIR_FD, EINVAL)
// CMD: args="-1 0 file 9" cleanup="9 -"                 # bad_fd (EBADF)
// CMD: args="43 0 file 20" cleanup="20 -"               # file_fd (FILE_FD, ENOTDIR)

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
#ifdef __wasm__
WALI_IMPORT("SYS_unlinkat") long do_unlinkat(int, const char *, int);
#else
#define do_unlinkat(...) syscall(SYS_unlinkat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int flags = ARG(2);
    const char *path = argv[3];
    int error = ARG(4);
    return result(do_unlinkat(fd, path, flags)) != -error;
}
#endif
