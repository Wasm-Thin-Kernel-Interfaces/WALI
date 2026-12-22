#ifndef WALI_FD_FIXTURE_H
#define WALI_FD_FIXTURE_H

#define _GNU_SOURCE
#include "test_args.h"
#include <sys/socket.h>

enum { FILE_FD = 42, COPY_FD, DIR_FD, PATH_FD, PIPE_FD, SOCKET_FD, REMOVED_FD, OTHER_FD, DELETED_DIR, EMPTY_FD };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(make_file("file", "abcdef", 0600) == 0);
    CHECK(inherit_fd(open("file", O_RDWR | O_APPEND), FILE_FD) == 0);
    CHECK(lseek(FILE_FD, 2, SEEK_SET) == 2);
    CHECK(dup2(FILE_FD, COPY_FD) == COPY_FD);
    CHECK(inherit_fd(open("file", O_RDONLY), OTHER_FD) == 0);
    CHECK(mkdir("dir", 0700) == 0);
    CHECK(inherit_fd(open("dir", O_RDONLY | O_DIRECTORY), DIR_FD) == 0);
    CHECK(inherit_fd(open("dir", O_PATH), PATH_FD) == 0);
    int p[2];
    CHECK(pipe(p) == 0 && inherit_fd(p[0], PIPE_FD) == 0);
    CHECK(inherit_fd(socket(AF_UNIX, SOCK_DGRAM, 0), SOCKET_FD) == 0);
    CHECK(mkdir("gone", 0700) == 0);
    CHECK(inherit_fd(open("gone", O_DIRECTORY), DELETED_DIR) == 0);
    CHECK(rmdir("gone") == 0);
    CHECK(inherit_fd(open("removed", O_RDWR | O_CREAT, 0600), REMOVED_FD) == 0);
    return unlink("removed");
}
#endif
#endif
