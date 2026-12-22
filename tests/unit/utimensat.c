// args="fd path flags atime_ns mtime_ns error"  cleanup="flags atime_ns mtime_ns error"
// CMD: args="42 file 0 1 999999999 0" cleanup="0 1 999999999 0"        # precision (DIR_FD)
// CMD: args="-100 dir/file 0 0 0 0" cleanup="0 0 0 0"                  # epoch (AT_FDCWD)
// CMD: args="42 file 0 1073741822 123 0" cleanup="0 1073741822 123 0"  # omit_atime (DIR_FD, UTIME_OMIT)
// CMD: args="42 file 0 456 1073741822 0" cleanup="0 456 1073741822 0"  # omit_mtime (DIR_FD, UTIME_OMIT)
// CMD: args="42 link 0 1 2 0" cleanup="0 1 2 0"                        # follow (DIR_FD)
// CMD: args="42 link 256 1 2 0" cleanup="256 1 2 0"                    # nofollow (DIR_FD, AT_SYMLINK_NOFOLLOW)
// CMD: args="42 file 0 -1 0 22" cleanup="0 -1 0 22"                    # bad_atime (DIR_FD, EINVAL)
// CMD: args="42 file 0 0 1000000000 22" cleanup="0 0 1000000000 22"    # bad_mtime (DIR_FD, EINVAL)
// CMD: args="42 file -1 0 0 22" cleanup="-1 0 0 22"                    # bad_flags (DIR_FD, EINVAL)
// CMD: args="42 absent 0 0 0 2" cleanup="0 0 0 2"                      # missing (DIR_FD, ENOENT)
// CMD: args="-1 file 0 0 0 9" cleanup="0 0 0 9"                        # bad_fd (EBADF)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 4);
    int flags = ARG(0);
    long atime_ns = ARG(1);
    long mtime_ns = ARG(2);
    int error = ARG(3);
    struct stat st;
    int link = flags == AT_SYMLINK_NOFOLLOW;
    CHECK(lstat(link ? "dir/link" : "dir/file", &st) == 0);
    if (error || atime_ns == UTIME_OMIT) CHECK(st.st_atime == 100);
    else CHECK(st.st_atime == 0 && st.st_atim.tv_nsec == atime_ns);
    if (error || mtime_ns == UTIME_OMIT) CHECK(st.st_mtime == 200);
    else CHECK(st.st_mtime == 2000 && st.st_mtim.tv_nsec == mtime_ns);
    if (link) CHECK(stat("dir/file", &st) == 0 && st.st_mtime == 200);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_utimensat") long do_utimensat(int, const char *, const struct timespec *, int);
#else
#define do_utimensat(...) syscall(SYS_utimensat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    int fd = ARG(1);
    const char *path = argv[2];
    int flags = ARG(3);
    long atime_ns = ARG(4);
    long mtime_ns = ARG(5);
    int error = ARG(6);
    struct timespec ts[] = {{0, atime_ns}, {2000, mtime_ns}};
    return result(do_utimensat(fd, path, ts, flags)) != -error;
}
#endif
