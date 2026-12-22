// setup="kind"  args="fd start length advice error"
// CMD: setup="file_rw" args="42 0 0 0 0"          # reset (POSIX_FADV_NORMAL)
// CMD: setup="read_only" args="42 3 2 1 0"        # random (POSIX_FADV_RANDOM)
// CMD: setup="file_rw" args="42 2 0 2 0"          # sequential (POSIX_FADV_SEQUENTIAL)
// CMD: setup="file_rw" args="42 8 6 3 0"          # prefetch (POSIX_FADV_WILLNEED)
// CMD: setup="sparse" args="42 4294967298 3 4 0"  # discard (LARGE_OFFSET, POSIX_FADV_DONTNEED)
// CMD: setup="file_rw" args="42 0 10 5 0"         # no_reuse (POSIX_FADV_NOREUSE)
// CMD: setup="pipe_data" args="42 0 0 0 29"       # pipe (POSIX_FADV_NORMAL, ESPIPE)
// CMD: setup="bad_fd" args="-1 0 0 0 9"           # invalid_fd (POSIX_FADV_NORMAL, EBADF)
// CMD: setup="file_rw" args="42 0 0 -1 22"        # bad_advice (EINVAL)
// CMD: setup="file_rw" args="42 0 -1 0 22"        # negative (POSIX_FADV_NORMAL, EINVAL)

#include "io_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum fixture kind = io_kind(argv[0]);
    return setup_io(kind, 0);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_fadvise") long advise(int, long long, long long, int);
#else
#define advise(...) syscall(SYS_fadvise64, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int fd = ARG(1);
    long long start = ARG(2);
    long long length = ARG(3);
    int advice = ARG(4);
    int error = ARG(5);
    return result(advise(fd, start, length, advice)) != -error;
}
#endif
