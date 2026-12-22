#ifndef WALI_OWNERSHIP_H
#define WALI_OWNERSHIP_H
#define _GNU_SOURCE
#include "test_args.h"

enum { FILE_FD = 42, DIR_FD, PATH_FD, DELETED_FD, PIPE_FD };
enum { KEEP = -1, ROOT_ID = 0 };

#ifdef WALI_TEST_WRAPPER
// Use a sibling file to determine what the current credentials permit.
// The test and the oracle each operate on a fresh file.
static int setup_owner(int uid, int gid) {
    CHECK(make_file("ref", "", 0600) == 0);
    CHECK(mkdir("dir", 0700) == 0);
    CHECK(make_file("dir/file", "", 0600) == 0);
    CHECK(link("dir/file", "hard") == 0);
    CHECK(symlink("file", "dir/link") == 0);
    CHECK(symlink("missing", "dir/dangling") == 0);
    CHECK(symlink("loop", "dir/loop") == 0);
    CHECK(inherit_fd(open("dir/file", O_RDONLY), FILE_FD) == 0);
    CHECK(inherit_fd(open("dir", O_DIRECTORY), DIR_FD) == 0);
    CHECK(inherit_fd(open("dir/file", O_PATH), PATH_FD) == 0);
    CHECK(inherit_fd(open("gone", O_CREAT | O_RDWR, 0600), DELETED_FD) == 0);
    CHECK(unlink("gone") == 0);
    int p[2];
    CHECK(pipe(p) == 0 && inherit_fd(p[0], PIPE_FD) == 0);
    set_numeric_arg(chown("ref", uid, gid) ? errno : 0);
    return 0;
}

static int check_owner(void) {
    struct stat ref, actual;
    CHECK(stat("ref", &ref) == 0 && stat("dir/file", &actual) == 0);
    return ref.st_uid != actual.st_uid || ref.st_gid != actual.st_gid;
}
#else
static int expected_error(int error) {
    return error ? error : numeric_arg(argv[argc - 1]);
}
#endif
#endif
