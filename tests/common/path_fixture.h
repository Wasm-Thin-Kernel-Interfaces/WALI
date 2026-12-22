#ifndef WALI_PATH_FIXTURE_H
#define WALI_PATH_FIXTURE_H

#define _GNU_SOURCE
#include "test_args.h"

enum { DIR_FD = 42, FILE_FD, LINK_FD };
#define DATA "data"
#define TARGET "file"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    umask(0027);
    CHECK(mkdir("dir", 0777) == 0);
    CHECK(mkdir("dir/empty", 0777) == 0);
    CHECK(make_file("dir/file", DATA, 0640) == 0);
    CHECK(make_file("dir/exec", "script", 0750) == 0);
    CHECK(link("dir/file", "dir/hard") == 0);
    CHECK(symlink(TARGET, "dir/link") == 0);
    CHECK(symlink("absent", "dir/dangling") == 0);
    CHECK(symlink("loop", "dir/loop") == 0);
    CHECK(symlink("empty", "dir/subdir") == 0);
    CHECK(mkfifo("dir/fifo", 0600) == 0);
    struct timespec times[] = {{100, 0}, {200, 0}};
    CHECK(utimensat(AT_FDCWD, "dir/file", times, 0) == 0);
    CHECK(inherit_fd(open("dir", O_RDONLY | O_DIRECTORY), DIR_FD) == 0);
    CHECK(inherit_fd(open("dir/file", O_RDWR), FILE_FD) == 0);
    return inherit_fd(open("dir/link", O_PATH | O_NOFOLLOW), LINK_FD);
}

static inline int missing(const char *path) {
    struct stat st;
    return lstat(path, &st) == -1 && errno == ENOENT;
}

static inline int has_target(const char *path, const char *target) {
    char buf[128];
    ssize_t n = readlink(path, buf, sizeof(buf));
    return n == (ssize_t)strlen(target) && !memcmp(buf, target, n);
}

static inline int same_node(const char *a, const char *b) {
    struct stat x, y;
    return lstat(a, &x) == 0 && lstat(b, &y) == 0 &&
           x.st_dev == y.st_dev && x.st_ino == y.st_ino;
}
#endif
#endif
