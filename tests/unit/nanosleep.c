// args="sec nsec mode error"
// CMD: args="0 1000000 0 0"      # short (NO_REMAINDER)
// CMD: args="0 0 1 0"            # zero (SEPARATE)
// CMD: args="0 1000 2 0"         # aliased (ALIAS)
// CMD: args="-1 0 1 22"          # negative_sec (SEPARATE, EINVAL)
// CMD: args="0 -1 1 22"          # negative_nsec (SEPARATE, EINVAL)
// CMD: args="0 1000000000 0 22"  # overflow (NO_REMAINDER, EINVAL)
// CMD: args="0 4294967296 1 22"  # wide_nsec ({0,1LL<<32}, SEPARATE, EINVAL)
// CMD: args="0 0 3 14"           # null_request (NO_REQUEST, EFAULT)

#include "test_args.h"

enum { NO_REMAINDER, SEPARATE, ALIAS, NO_REQUEST };
#ifdef __wasm__
WALI_IMPORT("SYS_nanosleep") long do_sleep(const struct timespec *, struct timespec *);
#else
#define do_sleep(...) syscall(SYS_nanosleep, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    struct timespec request = {ARG(1), ARG(2)};
    int mode = ARG(3);
    int error = ARG(4);
    struct timespec req = request, rem = {42, 43}, begin, end;
    struct timespec *out = mode == ALIAS ? &req : mode == SEPARATE ? &rem : NULL;
    if (!error) CHECK(wali_syscall_clock_gettime(CLOCK_MONOTONIC, &begin) == 0);
    CHECK(result(do_sleep(mode == NO_REQUEST ? NULL : &req, out)) == -error);
    if (!error) {
        CHECK(wali_syscall_clock_gettime(CLOCK_MONOTONIC, &end) == 0);
        CHECK((end.tv_sec - begin.tv_sec) * 1000000000LL + end.tv_nsec - begin.tv_nsec >= req.tv_nsec);
    }
    CHECK(rem.tv_sec == 42 && rem.tv_nsec == 43);
    return req.tv_sec != request.tv_sec || req.tv_nsec != request.tv_nsec;
}
