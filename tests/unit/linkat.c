// args="from src to dst flags error"  cleanup="original"
// CMD: args="42 file 42 new 0 0" cleanup="dir/file"          # file (DIR_FD)
// CMD: args="42 link 42 new 0 0" cleanup="dir/link"          # symlink (DIR_FD)
// CMD: args="42 dangling 42 new 0 0" cleanup="dir/dangling"  # dangling (DIR_FD)
// CMD: args="42 fifo 42 new 0 0" cleanup="dir/fifo"          # fifo (DIR_FD)
// CMD: args="42 empty 42 new 0 1" cleanup="-"                # directory (DIR_FD, EPERM)
// CMD: args="42 file 42 exec 0 17" cleanup="-"               # exists (DIR_FD, EEXIST)
// CMD: args="42 absent 42 new 0 2" cleanup="-"               # missing (DIR_FD, ENOENT)
// CMD: args="42 file 42 file/new 0 20" cleanup="-"           # bad_parent (DIR_FD, ENOTDIR)
// CMD: args="42 loop/child 42 new 0 40" cleanup="-"          # loop (DIR_FD, ELOOP)
// CMD: args="42 link 42 new 1024 0" cleanup="dir/file"       # follow (DIR_FD, AT_SYMLINK_FOLLOW)
// CMD: args="42 dangling 42 new 1024 2" cleanup="-"          # follow_broken (DIR_FD, AT_SYMLINK_FOLLOW, ENOENT)
// CMD: args="-1 file 42 new 0 9" cleanup="-"                 # bad_source (DIR_FD, EBADF)
// CMD: args="42 file -1 new 0 9" cleanup="-"                 # bad_dest (DIR_FD, EBADF)
// CMD: args="42 file 42 new -1 22" cleanup="-"               # bad_flags (DIR_FD, EINVAL)
// CMD: args="-100 dir/file 42 new 0 0" cleanup="dir/file"    # cwd (AT_FDCWD, DIR_FD)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 1);
    const char *original = optional_arg(argv[0]);
    if (original) return !same_node(original, "dir/new");
    CHECK(missing("dir/new") && missing("new"));
    CHECK(same_node("dir/file", "dir/hard"));
    return check_file("dir/exec", "script", 6);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_linkat") long do_linkat(int, const char *, int, const char *, int);
#else
#define do_linkat(...) syscall(SYS_linkat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    int from = ARG(1);
    const char *src = argv[2];
    int to = ARG(3);
    const char *dst = argv[4];
    int flags = ARG(5);
    int error = ARG(6);
    return result(do_linkat(from, src, to, dst, flags)) != -error;
}
#endif
