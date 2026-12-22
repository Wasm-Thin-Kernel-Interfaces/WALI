// args="fd path mode error"  cleanup="mode error changed"
// CMD: args="42 file 0 0" cleanup="0 0 dir/file"            # clear (DIR_FD)
// CMD: args="42 file 511 0" cleanup="511 0 dir/file"        # executable (DIR_FD, 0777)
// CMD: args="42 file 2541 0" cleanup="2541 0 dir/file"      # setuid (DIR_FD, 04755)
// CMD: args="42 file 1517 0" cleanup="1517 0 dir/file"      # setgid (DIR_FD, 02755)
// CMD: args="42 empty 1023 0" cleanup="1023 0 dir/empty"    # sticky (DIR_FD, 01777)
// CMD: args="42 link 384 0" cleanup="384 0 dir/file"        # follow (DIR_FD, 0600)
// CMD: args="42 fifo 432 0" cleanup="432 0 dir/fifo"        # fifo (DIR_FD, 0660)
// CMD: args="42 absent 448 2" cleanup="448 2 -"             # missing (DIR_FD, 0700, ENOENT)
// CMD: args="42 dangling 448 2" cleanup="448 2 -"           # dangling (DIR_FD, 0700, ENOENT)
// CMD: args="42 file/child 448 20" cleanup="448 20 -"       # not_dir (DIR_FD, 0700, ENOTDIR)
// CMD: args="42 loop 448 40" cleanup="448 40 -"             # loop (DIR_FD, 0700, ELOOP)
// CMD: args="-1 file 448 9" cleanup="448 9 -"               # bad_fd (0700, EBADF)
// CMD: args="43 file 448 20" cleanup="448 20 -"             # file_fd (FILE_FD, 0700, ENOTDIR)
// CMD: args="-100 dir/file 448 0" cleanup="448 0 dir/file"  # cwd (AT_FDCWD, 0700)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 3);
    int mode = ARG(0);
    int error = ARG(1);
    const char *changed = optional_arg(argv[2]);
    struct stat st;
    CHECK(has_target("dir/link", TARGET));
    CHECK(stat(error ? "dir/file" : changed, &st) == 0);
    return (st.st_mode & 07777) != (error ? 0640 : mode);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_fchmodat") long do_fchmodat(int, const char *, int, int);
#else
#define do_fchmodat(...) syscall(SYS_fchmodat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    const char *path = argv[2];
    int mode = ARG(3);
    int error = ARG(4);
    return result(do_fchmodat(fd, path, mode, 0)) != -error;
}
#endif
