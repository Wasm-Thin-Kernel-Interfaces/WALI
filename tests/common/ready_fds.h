#ifndef WALI_READY_FDS_H
#define WALI_READY_FDS_H
#include "test_args.h"

enum { READER = 42, WRITER, CLOSED_WRITER, INVALID = 63 };
enum state { EMPTY, READY, HANGUP, BUFFERED };

#ifdef WALI_TEST_WRAPPER
static int setup_pipe(enum state state) {
    int p[2];
    CHECK(pipe(p) == 0);
    CHECK(inherit_fd(p[0], READER) == 0 && inherit_fd(p[1], WRITER) == 0);
    if (state == READY || state == BUFFERED) CHECK(write(WRITER, "x", 1) == 1);
    if (state == HANGUP || state == BUFFERED) CHECK(close(WRITER) == 0);
    CHECK(pipe(p) == 0 && close(p[0]) == 0);
    return inherit_fd(p[1], CLOSED_WRITER);
}
#endif
#endif
