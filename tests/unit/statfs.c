// args="path error"
// CMD: args="dir/empty 0"        # directory
// CMD: args="dir/link 0"         # follow
// CMD: args="/proc/self 0"       # proc
// CMD: args="'' 2"               # empty (ENOENT)
// CMD: args="absent 2"           # missing (ENOENT)
// CMD: args="dir/dangling 2"     # dangling (ENOENT)
// CMD: args="dir/loop 40"        # loop (ELOOP)
// CMD: args="dir/file/child 20"  # component (ENOTDIR)
// CMD: args="dir 14"             # null_out (EFAULT)

#include "path_fixture.h"
#include <sys/statfs.h>

#ifdef __wasm__
WALI_IMPORT("SYS_statfs") long query(const char *, struct statfs *);
#else
#define query(...) syscall(SYS_statfs, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    const char *path = argv[1];
    int error = ARG(2);
    struct statfs st = {.f_type = 123};
    CHECK(result(query(path, error == EFAULT ? NULL : &st)) == -error);
    if (error) return st.f_type != 123;
    CHECK(st.f_type && st.f_bsize > 0 && st.f_namelen > 0);
    CHECK(st.f_bavail <= st.f_bfree && st.f_bfree <= st.f_blocks);
    return path[0] == '/' && st.f_type != 0x9fa0; // PROC_SUPER_MAGIC
}
