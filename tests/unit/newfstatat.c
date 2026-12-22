// args="fd flags path error mode size links"
// CMD: args="42 0 file 0 33184 4 2"        # file (DIR_FD, S_IFREG|0640)
// CMD: args="42 0 empty 0 16872 -1 0"      # directory (DIR_FD, S_IFDIR|0750)
// CMD: args="42 0 fifo 0 4480 0 1"         # fifo (DIR_FD, S_IFIFO|0600)
// CMD: args="42 0 absent 2 0 0 0"          # missing (DIR_FD, ENOENT)
// CMD: args="42 0 file/child 20 0 0 0"     # bad_component (DIR_FD, ENOTDIR)
// CMD: args="42 0 subdir/ 0 16872 -1 0"    # trailing_slash (DIR_FD, S_IFDIR|0750)
// CMD: args="42 0 loop/child 40 0 0 0"     # intermediate (DIR_FD, ELOOP)
// CMD: args="42 0 link 0 33184 4 2"        # follow (DIR_FD, S_IFREG|0640)
// CMD: args="42 0 dangling 2 0 0 0"        # dangling (DIR_FD, ENOENT)
// CMD: args="42 256 dangling 0 40960 6 1"  # nofollow (DIR_FD, AT_SYMLINK_NOFOLLOW, S_IFLNK)
// CMD: args="43 4096 '' 0 33184 4 2"       # empty_path (FILE_FD, AT_EMPTY_PATH, S_IFREG|0640)
// CMD: args="-1 0 file 9 0 0 0"            # bad_fd (EBADF)
// CMD: args="42 -1 file 22 0 0 0"          # bad_flags (DIR_FD, EINVAL)
// CMD: args="-100 0 dir/exec 0 33256 6 1"  # cwd (AT_FDCWD, S_IFREG|0750)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_newfstatat") long do_newfstatat(int, const char *, struct stat *, int);
#else
#define do_newfstatat(...) syscall(SYS_newfstatat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 8);
    int fd = ARG(1);
    int flags = ARG(2);
    const char *path = argv[3];
    int error = ARG(4);
    int mode = ARG(5);
    int size = ARG(6);
    int links = ARG(7);
    struct stat st = {0};
    CHECK(result(do_newfstatat(fd, path, &st, flags)) == -error);
    if (error) return 0;
    CHECK((st.st_mode & S_IFMT) == (mode & S_IFMT));
    if (!S_ISLNK(st.st_mode)) CHECK((st.st_mode & 0777) == (mode & 0777));
    if (size >= 0) CHECK(st.st_size == size);
    if (links) CHECK(st.st_nlink == links);
    return 0;
}
#endif
