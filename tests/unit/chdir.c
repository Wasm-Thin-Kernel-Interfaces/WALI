// args="path error suffix"
// CMD: args="/ 0 /"                    # root
// CMD: args="dir 0 /dir"               # relative
// CMD: args="dir/empty/ 0 /dir/empty"  # nested
// CMD: args="dir/subdir 0 /dir/empty"  # symlink
// CMD: args="dir/empty/.. 0 /dir"      # parent
// CMD: args="dir/file 20 -"            # file (ENOTDIR)
// CMD: args="dir/absent 2 -"           # missing (ENOENT)
// CMD: args="'' 2 -"                   # empty (ENOENT)
// CMD: args="dir/loop 40 -"            # loop (ELOOP)
// CMD: args="dir/dangling 2 -"         # dangling (ENOENT)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *path = argv[1];
    int error = ARG(2);
    const char *suffix = optional_arg(argv[3]);
    char before[4096], after[4096];
    long n = wali_syscall_getcwd(before, sizeof(before));
    CHECK(n > 0 && n <= sizeof(before));
    CHECK(result(wali_syscall_chdir(path)) == -error);
    long m = wali_syscall_getcwd(after, sizeof(after));
    if (error) return m != n || memcmp(before, after, n);
    if (path[0] == '/') return m != 2 || memcmp(after, "/", 2);
    CHECK(m == n + strlen(suffix) && m <= sizeof(after));
    return memcmp(before, after, n - 1) || memcmp(after + n - 1, suffix, strlen(suffix) + 1);
}
#endif
