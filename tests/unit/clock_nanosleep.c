// args="clock flags sec nsec error"
// CMD: args="1 0 0 1000000 0"      # relative (CLOCK_MONOTONIC)
// CMD: args="0 0 0 1000 0"         # realtime (CLOCK_REALTIME)
// CMD: args="7 0 0 1000 0"         # boottime (CLOCK_BOOTTIME)
// CMD: args="0 1 1 0 0"            # past (CLOCK_REALTIME, TIMER_ABSTIME)
// CMD: args="1 0 -1 0 22"          # negative_sec (CLOCK_MONOTONIC, EINVAL)
// CMD: args="1 0 0 -1 22"          # negative_nsec (CLOCK_MONOTONIC, EINVAL)
// CMD: args="1 0 0 1000000000 22"  # overflow (CLOCK_MONOTONIC, EINVAL)
// CMD: args="9999 0 0 0 22"        # bad_clock (EINVAL)
// CMD: args="3 0 0 0 95"           # thread (CLOCK_THREAD_CPUTIME_ID, EOPNOTSUPP)

#include "test_args.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    clockid_t clock = ARG(1);
    int flags = ARG(2);
    struct timespec request = {ARG(3), ARG(4)};
    int error = ARG(5);
    struct timespec remaining = {-1, -1};
    CHECK(result(wali_syscall_clock_nanosleep(clock, flags, &request, &remaining)) == -error);
    return remaining.tv_sec != -1 || remaining.tv_nsec != -1;
}
#endif
