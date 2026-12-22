// args="fd path size expected bytes"
// CMD: args="42 link 8 4 file"        # room (DIR_FD)
// CMD: args="42 link 4 4 file"        # exact (DIR_FD)
// CMD: args="42 link 2 2 fi"          # truncate (DIR_FD)
// CMD: args="42 link 0 -22 ''"        # zero (DIR_FD, -EINVAL)
// CMD: args="42 dangling 8 6 absent"  # dangling (DIR_FD)
// CMD: args="42 loop 8 4 loop"        # self (DIR_FD)
// CMD: args="42 file 8 -22 ''"        # regular (DIR_FD, -EINVAL)
// CMD: args="42 absent 8 -2 ''"       # missing (DIR_FD, -ENOENT)
// CMD: args="42 file/child 8 -20 ''"  # bad_component (DIR_FD, -ENOTDIR)
// CMD: args="-1 link 8 -9 ''"         # bad_fd (-EBADF)
// CMD: args="44 '' 8 4 file"          # link_fd (LINK_FD)
// CMD: args="-100 dir/link 8 4 file"  # cwd (AT_FDCWD)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_readlinkat") long do_readlinkat(int, const char *, char *, size_t);
#else
#define do_readlinkat(...) syscall(SYS_readlinkat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    const char *path = argv[2];
    int size = ARG(3);
    int want = ARG(4);
    const char *bytes = argv[5];
    char buf[] = "##########", expected[] = "##########";
    size_t length = strlen(bytes);
    CHECK(length < sizeof(expected) && length == (want > 0 ? (size_t)want : 0));
    memcpy(expected + 1, bytes, length);
    CHECK(result(do_readlinkat(fd, path, buf + 1, size)) == want);
    return memcmp(buf, expected, sizeof(buf)) != 0;
}
#endif
