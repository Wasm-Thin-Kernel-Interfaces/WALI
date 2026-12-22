// args="path mode error"  cleanup="mode created"
// CMD: args="dir/new 511 0" cleanup="511 dir/new"                     # masked (0777)
// CMD: args="dir/new 0 0" cleanup="0 dir/new"                         # no_mode
// CMD: args="dir/new 1023 0" cleanup="1023 dir/new"                   # sticky (01777)
// CMD: args="dir/new/ 448 0" cleanup="448 dir/new"                    # slash (0700)
// CMD: args="dir/subdir/nested 457 0" cleanup="457 dir/empty/nested"  # via_link (0711)
// CMD: args="dir/file 448 17" cleanup="448 -"                         # regular (0700, EEXIST)
// CMD: args="dir/empty 448 17" cleanup="448 -"                        # existing (0700, EEXIST)
// CMD: args="dir/dangling 448 17" cleanup="448 -"                     # dangling (0700, EEXIST)
// CMD: args="dir/absent/child 448 2" cleanup="448 -"                  # missing (0700, ENOENT)
// CMD: args="dir/file/child 448 20" cleanup="448 -"                   # not_dir (0700, ENOTDIR)
// CMD: args="dir/loop/child 448 40" cleanup="448 -"                   # loop (0700, ELOOP)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 2);
    int mode = ARG(0);
    const char *created = optional_arg(argv[1]);
    struct stat st;
    if (!created) {
        CHECK(missing("dir/new") && missing("new"));
        CHECK(has_target("dir/dangling", "absent"));
        return check_file("dir/file", DATA, 4);
    }
    CHECK(lstat(created, &st) == 0 && S_ISDIR(st.st_mode));
    CHECK((st.st_mode & 01777) == (mode & ~0027));
    return chmod(created, 0700);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *path = argv[1];
    int mode = ARG(2);
    int error = ARG(3);
    return result(wali_syscall_mkdir(path, mode)) != -error;
}
#endif
