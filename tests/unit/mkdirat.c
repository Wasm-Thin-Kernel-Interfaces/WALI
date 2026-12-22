// args="fd path mode error"  cleanup="mode created"
// CMD: args="42 new 511 0" cleanup="511 dir/new"                     # masked (DIR_FD, 0777)
// CMD: args="42 new 0 0" cleanup="0 dir/new"                         # no_mode (DIR_FD)
// CMD: args="42 new 1023 0" cleanup="1023 dir/new"                   # sticky (DIR_FD, 01777)
// CMD: args="42 new/ 448 0" cleanup="448 dir/new"                    # slash (DIR_FD, 0700)
// CMD: args="42 subdir/nested 457 0" cleanup="457 dir/empty/nested"  # via_link (DIR_FD, 0711)
// CMD: args="42 file 448 17" cleanup="448 -"                         # regular (DIR_FD, 0700, EEXIST)
// CMD: args="42 empty 448 17" cleanup="448 -"                        # existing (DIR_FD, 0700, EEXIST)
// CMD: args="42 dangling 448 17" cleanup="448 -"                     # dangling (DIR_FD, 0700, EEXIST)
// CMD: args="42 absent/child 448 2" cleanup="448 -"                  # missing (DIR_FD, 0700, ENOENT)
// CMD: args="42 file/child 448 20" cleanup="448 -"                   # not_dir (DIR_FD, 0700, ENOTDIR)
// CMD: args="42 loop/child 448 40" cleanup="448 -"                   # loop (DIR_FD, 0700, ELOOP)
// CMD: args="-1 new 448 9" cleanup="448 -"                           # invalid_fd (0700, EBADF)
// CMD: args="43 new 448 20" cleanup="448 -"                          # file_fd (FILE_FD, 0700, ENOTDIR)
// CMD: args="-100 new 448 0" cleanup="448 new"                       # cwd (AT_FDCWD, 0700)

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
#ifdef __wasm__
WALI_IMPORT("SYS_mkdirat") long do_mkdirat(int, const char *, int);
#else
#define do_mkdirat(...) syscall(SYS_mkdirat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    const char *path = argv[2];
    int mode = ARG(3);
    int error = ARG(4);
    return result(do_mkdirat(fd, path, mode)) != -error;
}
#endif
