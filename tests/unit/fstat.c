// setup="type links size"  args="type links size"
// CMD: setup="32768 1 4" args="32768 1 4"                    # regular (S_IFREG)
// CMD: setup="32768 0 4" args="32768 0 4"                    # unlinked (S_IFREG)
// CMD: setup="32768 2 4" args="32768 2 4"                    # hard_link (S_IFREG)
// CMD: setup="32768 1 4294967303" args="32768 1 4294967303"  # large (S_IFREG, 0x100000007LL)
// CMD: setup="16384 -1 -1" args="16384 -1 -1"                # directory (S_IFDIR)
// CMD: setup="40960 1 6" args="40960 1 6"                    # symlink (S_IFLNK)
// CMD: setup="4096 1 0" args="4096 1 0"                      # pipe (S_IFIFO)
// CMD: setup="49152 1 0" args="49152 1 0"                    # socket (S_IFSOCK)
// CMD: setup="0 0 0" args="0 0 0"                            # invalid

#define _GNU_SOURCE
#include "test_args.h"
#include <sys/socket.h>

enum { FD = 42 };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 3);
    int type = ARG(0);
    int links = ARG(1);
    long long size = ARG(2);
    int p[2];
    switch (type) {
    case S_IFREG:
        CHECK(make_file("file", "data", 0640) == 0);
        CHECK(inherit_fd(open("file", O_RDWR), FD) == 0);
        if (!links) return unlink("file");
        if (links == 2) return link("file", "other");
        return ftruncate(FD, size);
    case S_IFDIR: return inherit_fd(open(".", O_DIRECTORY), FD);
    case S_IFLNK:
        CHECK(symlink("absent", "link") == 0);
        return inherit_fd(open("link", O_PATH | O_NOFOLLOW), FD);
    case S_IFIFO:
        CHECK(pipe(p) == 0);
        return inherit_fd(p[0], FD);
    case S_IFSOCK: return inherit_fd(socket(AF_UNIX, SOCK_STREAM, 0), FD);
    default: return 0;
    }
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_fstat") long do_fstat(int, struct stat *);
#else
#define do_fstat(...) syscall(SYS_fstat, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int type = ARG(1);
    int links = ARG(2);
    long long size = ARG(3);
    struct stat st = {0};
    long r = result(do_fstat(type ? FD : -1, &st));
    if (!type) return r != -EBADF;
    CHECK(r == 0 && (st.st_mode & S_IFMT) == type);
    if (links >= 0) CHECK(st.st_nlink == links);
    if (size >= 0) CHECK(st.st_size == size);
    return 0;
}
#endif
