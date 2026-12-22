// args="fd type error"
// CMD: args="42 0 0"           # file (FILE_FD)
// CMD: args="44 0 0"           # directory (DIR_FD)
// CMD: args="45 0 0"           # path_only (PATH_FD)
// CMD: args="48 0 0"           # unlinked (REMOVED_FD)
// CMD: args="50 0 0"           # removed_dir (DELETED_DIR)
// CMD: args="46 1346981957 0"  # pipe (PIPE_FD)
// CMD: args="47 1397703499 0"  # socket (SOCKET_FD)
// CMD: args="42 0 14"          # null_out (FILE_FD, EFAULT)
// CMD: args="-1 0 9"           # invalid_fd (EBADF)

#include "fd_fixture.h"
#include <sys/statfs.h>

#ifdef __wasm__
WALI_IMPORT("SYS_fstatfs") long query(int, struct statfs *);
#else
#define query(...) syscall(SYS_fstatfs, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int type = ARG(2);
    int error = ARG(3);
    struct statfs st = {.f_type = 123};
    CHECK(result(query(fd, error == EFAULT ? NULL : &st)) == -error);
    if (error) return st.f_type != 123;
    CHECK(st.f_type && st.f_bsize > 0 && st.f_namelen > 0);
    if (type) return st.f_type != type;
    struct statfs ref;
    CHECK(query(COPY_FD, &ref) == 0);
    return st.f_type != ref.f_type || st.f_bsize != ref.f_bsize ||
           memcmp(&st.f_fsid, &ref.f_fsid, sizeof(st.f_fsid));
}
