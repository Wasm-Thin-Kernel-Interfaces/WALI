#ifndef WALI_IO_FIXTURE_H
#define WALI_IO_FIXTURE_H

#include "test_args.h"

enum { FD = 42 };
#define LARGE_OFFSET (0x100000000LL + 2)
#define ORIGINAL "0123456789"

enum fixture {
    FILE_RW, READ_ONLY, WRITE_ONLY, APPEND, DIRECTORY, BAD_FD,
    PIPE_EMPTY, PIPE_EOF, PIPE_DATA, PIPE_WRITER, FULL, SPARSE
};

#ifdef WALI_TEST_WRAPPER
static inline enum fixture io_kind(const char *name) {
    static const char *const kinds[] = {
        [FILE_RW] = "file_rw", [READ_ONLY] = "read_only", [WRITE_ONLY] = "write_only",
        [APPEND] = "append", [DIRECTORY] = "directory", [BAD_FD] = "bad_fd",
        [PIPE_EMPTY] = "pipe_empty", [PIPE_EOF] = "pipe_eof", [PIPE_DATA] = "pipe_data",
        [PIPE_WRITER] = "pipe_writer", [FULL] = "full", [SPARSE] = "sparse",
    };
    for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++)
        if (!strcmp(kinds[i], name)) return i;
    fprintf(stderr, "Unknown I/O fixture %s\n", name);
    exit(125);
}

static int setup_io(enum fixture kind, off_t offset) {
    int pipefd[2];
    if (kind == DIRECTORY) return inherit_fd(open(".", O_RDONLY | O_DIRECTORY), FD);
    if (kind == FULL) return inherit_fd(open("/dev/full", O_WRONLY), FD);
    if (kind == BAD_FD) return 0;
    if (kind == PIPE_EMPTY || kind == PIPE_EOF || kind == PIPE_DATA || kind == PIPE_WRITER) {
        CHECK(pipe(pipefd) == 0);
        if (kind == PIPE_WRITER) return inherit_fd(pipefd[1], FD);
        if (kind == PIPE_DATA) CHECK(write(pipefd[1], "abc", 3) == 3);
        if (kind == PIPE_EMPTY) CHECK(fcntl(pipefd[0], F_SETFL, O_NONBLOCK) == 0);
        else CHECK(close(pipefd[1]) == 0);
        return inherit_fd(pipefd[0], FD);
    }
    CHECK(make_file("data", ORIGINAL, 0600) == 0);
    int flags = kind == READ_ONLY ? O_RDONLY : kind == WRITE_ONLY ? O_WRONLY : O_RDWR;
    int fd = open("data", flags | (kind == APPEND ? O_APPEND : 0));
    CHECK(fd >= 0);
    if (kind == SPARSE) CHECK(pwrite(fd, "XYZ", 3, LARGE_OFFSET) == 3);
    CHECK(lseek(fd, offset, SEEK_SET) == offset);
    return inherit_fd(fd, FD);
}
#endif

#endif
