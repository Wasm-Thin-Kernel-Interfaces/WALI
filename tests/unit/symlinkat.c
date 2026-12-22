// args="target fd path error"  cleanup="target created"
// CMD: args="file 42 new 0" cleanup="file dir/new"                          # relative (DIR_FD)
// CMD: args="/not/a/real/path 42 new 0" cleanup="/not/a/real/path dir/new"  # absolute (DIR_FD)
// CMD: args="../dir//./file 42 new 0" cleanup="../dir//./file dir/new"      # verbatim (DIR_FD)
// CMD: args="new 42 new 0" cleanup="new dir/new"                            # self_loop (DIR_FD)
// CMD: args="../file 42 subdir/new 0" cleanup="../file dir/empty/new"       # via_link (DIR_FD)
// CMD: args="'' 42 new 2" cleanup="'' -"                                    # empty (DIR_FD, ENOENT)
// CMD: args="x 42 file 17" cleanup="x -"                                    # exists (DIR_FD, EEXIST)
// CMD: args="x 42 dangling 17" cleanup="x -"                                # dangling (DIR_FD, EEXIST)
// CMD: args="x 42 absent/new 2" cleanup="x -"                               # missing (DIR_FD, ENOENT)
// CMD: args="x 42 file/new 20" cleanup="x -"                                # not_dir (DIR_FD, ENOTDIR)
// CMD: args="x 42 loop/new 40" cleanup="x -"                                # loop (DIR_FD, ELOOP)
// CMD: args="x -1 new 9" cleanup="x -"                                      # bad_fd (EBADF)
// CMD: args="x 43 new 20" cleanup="x -"                                     # file_fd (FILE_FD, ENOTDIR)
// CMD: args="dir/file -100 new 0" cleanup="dir/file new"                    # cwd (AT_FDCWD)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 2);
    const char *target = argv[0];
    const char *created = optional_arg(argv[1]);
    if (created) return !has_target(created, target);
    CHECK(missing("dir/new") && missing("new"));
    CHECK(has_target("dir/dangling", "absent"));
    return check_file("dir/file", DATA, 4);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_symlinkat") long do_symlinkat(const char *, int, const char *);
#else
#define do_symlinkat(...) syscall(SYS_symlinkat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    const char *target = argv[1];
    int fd = ARG(2);
    const char *path = argv[3];
    int error = ARG(4);
    return result(do_symlinkat(target, fd, path)) != -error;
}
#endif
