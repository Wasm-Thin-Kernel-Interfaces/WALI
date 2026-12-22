// args="fd path flags error"  cleanup="flags check"
// CMD: args="42 file 0 0" cleanup="0 -"              # read (DIR_FD, O_RDONLY)
// CMD: args="42 new 193 0" cleanup="193 dir/new"     # create (DIR_FD, O_WRONLY|O_CREAT|O_EXCL)
// CMD: args="42 link 513 0" cleanup="513 dir/file"   # truncate (DIR_FD, O_WRONLY|O_TRUNC)
// CMD: args="42 file 192 17" cleanup="192 -"         # exists (DIR_FD, O_CREAT|O_EXCL, EEXIST)
// CMD: args="42 dangling 192 17" cleanup="192 -"     # exclusive_link (DIR_FD, O_CREAT|O_EXCL, EEXIST)
// CMD: args="42 absent 0 2" cleanup="0 -"            # missing (DIR_FD, O_RDONLY, ENOENT)
// CMD: args="42 empty 65536 0" cleanup="65536 -"     # directory (DIR_FD, O_RDONLY|O_DIRECTORY)
// CMD: args="42 file 65536 20" cleanup="65536 -"     # wrong_type (DIR_FD, O_DIRECTORY, ENOTDIR)
// CMD: args="42 empty 2 21" cleanup="2 -"            # write_dir (DIR_FD, O_RDWR, EISDIR)
// CMD: args="42 link 131072 40" cleanup="131072 -"   # nofollow (DIR_FD, O_NOFOLLOW, ELOOP)
// CMD: args="42 link 2228224 0" cleanup="2228224 -"  # path_link (DIR_FD, O_NOFOLLOW|O_PATH)
// CMD: args="42 fifo 2049 6" cleanup="2049 -"        # fifo (DIR_FD, O_WRONLY|O_NONBLOCK, ENXIO)
// CMD: args="-1 file 0 9" cleanup="0 -"              # invalid_fd (O_RDONLY, EBADF)
// CMD: args="43 file 0 20" cleanup="0 -"             # not_dir (FILE_FD, O_RDONLY, ENOTDIR)
// CMD: args="-1 / 65536 0" cleanup="65536 -"         # absolute (O_DIRECTORY)
// CMD: args="-100 dir/file 0 0" cleanup="0 -"        # cwd (AT_FDCWD, O_RDONLY)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 2);
    int flags = ARG(0);
    const char *check = optional_arg(argv[1]);
    CHECK(has_target("dir/link", TARGET));
    CHECK(missing("dir/absent"));
    if (check) {
        struct stat st;
        CHECK(stat(check, &st) == 0 && S_ISREG(st.st_mode));
        CHECK(st.st_size == 0 && (st.st_mode & 0777) == 0640);
    }
    if (!(flags & O_TRUNC)) CHECK(check_file("dir/file", DATA, 4) == 0);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_openat") long do_openat(int, const char *, int, int);
#else
#define do_openat(...) syscall(SYS_openat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int source_fd = ARG(1);
    const char *path = argv[2];
    int flags = open_flags(ARG(3));
    int error = ARG(4);
    long fd = result(do_openat(source_fd, path, flags, 0666));
    return error ? fd != -error : fd < 0;
}
#endif
