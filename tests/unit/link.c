// args="src dst error"  cleanup="original"
// CMD: args="dir/file dir/new 0" cleanup="dir/file"          # file
// CMD: args="dir/link dir/new 0" cleanup="dir/link"          # symlink
// CMD: args="dir/dangling dir/new 0" cleanup="dir/dangling"  # dangling
// CMD: args="dir/fifo dir/new 0" cleanup="dir/fifo"          # fifo
// CMD: args="dir/empty dir/new 1" cleanup="-"                # directory (EPERM)
// CMD: args="dir/file dir/exec 17" cleanup="-"               # exists (EEXIST)
// CMD: args="dir/absent dir/new 2" cleanup="-"               # missing (ENOENT)
// CMD: args="dir/file dir/file/new 20" cleanup="-"           # bad_parent (ENOTDIR)
// CMD: args="dir/loop/child dir/new 40" cleanup="-"          # loop (ELOOP)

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
WALI_IMPORT("SYS_link") long do_link(const char *, const char *);
#else
#define do_link(...) link(__VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *src = argv[1];
    const char *dst = argv[2];
    int error = ARG(3);
    return result(do_link(src, dst)) != -error;
}
#endif
