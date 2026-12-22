// args="path error"
// CMD: args="absent 2"           # missing (ENOENT)
// CMD: args="'' 2"               # empty (ENOENT)
// CMD: args="dir/file 13"        # permission (EACCES)
// CMD: args="dir 13"             # directory (EACCES)
// CMD: args="dir/loop 40"        # loop (ELOOP)
// CMD: args="dir/file/other 20"  # component (ENOTDIR)
// CMD: args="dir/dangling 2"     # dangling (ENOENT)
// CMD: args="/bin/sh 0"          # replace

#include "path_fixture.h"

#ifdef __wasm__
WALI_IMPORT("SYS_execve") long replace(const char *, char **, char **);
#else
#define replace(...) syscall(SYS_execve, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    const char *path = argv[1];
    int error = ARG(2);
    char *args[] = {"sh", "-c", "test \"$1\" = \"$WALI_VALUE\"", "sh", "two words", NULL};
    char *env[] = {"WALI_VALUE=two words", NULL};
    long r = result(replace(path, args, env));
    // A successful exec must replace this process and check argv and envp.
    return !error || r != -error;
}
