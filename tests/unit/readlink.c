// args="path size expected bytes"
// CMD: args="dir/link 8 4 file"        # room
// CMD: args="dir/link 4 4 file"        # exact
// CMD: args="dir/link 2 2 fi"          # truncate
// CMD: args="dir/link 0 -22 ''"        # zero (-EINVAL)
// CMD: args="dir/dangling 8 6 absent"  # dangling
// CMD: args="dir/loop 8 4 loop"        # self
// CMD: args="dir/file 8 -22 ''"        # regular (-EINVAL)
// CMD: args="dir/absent 8 -2 ''"       # missing (-ENOENT)
// CMD: args="dir/file/child 8 -20 ''"  # bad_component (-ENOTDIR)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_readlink") long do_readlink(const char *, char *, size_t);
#else
#define do_readlink(...) syscall(SYS_readlinkat, AT_FDCWD, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    const char *path = argv[1];
    int size = ARG(2);
    int want = ARG(3);
    const char *bytes = argv[4];
    char buf[] = "##########", expected[] = "##########";
    size_t length = strlen(bytes);
    CHECK(length < sizeof(expected) && length == (want > 0 ? (size_t)want : 0));
    memcpy(expected + 1, bytes, length);
    CHECK(result(do_readlink(path, buf + 1, size)) == want);
    return memcmp(buf, expected, sizeof(buf)) != 0;
}
#endif
