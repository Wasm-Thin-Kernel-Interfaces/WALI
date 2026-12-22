// args="target path error"  cleanup="target created"
// CMD: args="file dir/new 0" cleanup="file dir/new"                          # relative
// CMD: args="/not/a/real/path dir/new 0" cleanup="/not/a/real/path dir/new"  # absolute
// CMD: args="../dir//./file dir/new 0" cleanup="../dir//./file dir/new"      # verbatim
// CMD: args="new dir/new 0" cleanup="new dir/new"                            # self_loop
// CMD: args="../file dir/subdir/new 0" cleanup="../file dir/empty/new"       # via_link
// CMD: args="'' dir/new 2" cleanup="'' -"                                    # empty (ENOENT)
// CMD: args="x dir/file 17" cleanup="x -"                                    # exists (EEXIST)
// CMD: args="x dir/dangling 17" cleanup="x -"                                # dangling (EEXIST)
// CMD: args="x dir/absent/new 2" cleanup="x -"                               # missing (ENOENT)
// CMD: args="x dir/file/new 20" cleanup="x -"                                # not_dir (ENOTDIR)
// CMD: args="x dir/loop/new 40" cleanup="x -"                                # loop (ELOOP)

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
WALI_IMPORT("SYS_symlink") long do_symlink(const char *, const char *);
#else
#define do_symlink(...) symlink(__VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *target = argv[1];
    const char *path = argv[2];
    int error = ARG(3);
    return result(do_symlink(target, path)) != -error;
}
#endif
