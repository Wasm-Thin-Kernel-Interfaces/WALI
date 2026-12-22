// args="clock error no_buffer"
// CMD: args="0 0 0"      # realtime (CLOCK_REALTIME)
// CMD: args="1 0 0"      # monotonic (CLOCK_MONOTONIC)
// CMD: args="4 0 0"      # raw (CLOCK_MONOTONIC_RAW)
// CMD: args="7 0 0"      # boottime (CLOCK_BOOTTIME)
// CMD: args="2 0 0"      # process (CLOCK_PROCESS_CPUTIME_ID)
// CMD: args="3 0 0"      # thread (CLOCK_THREAD_CPUTIME_ID)
// CMD: args="5 0 0"      # coarse_real (CLOCK_REALTIME_COARSE)
// CMD: args="6 0 0"      # coarse_mono (CLOCK_MONOTONIC_COARSE)
// CMD: args="9999 22 0"  # invalid (EINVAL)
// CMD: args="1 0 1"      # no_buffer (CLOCK_MONOTONIC)

#include "test_args.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    clockid_t clock = ARG(1);
    int error = ARG(2);
    int no_buffer = ARG(3);
    struct timespec ts = {-1, -1};
    CHECK(result(wali_syscall_clock_getres(clock, no_buffer ? NULL : &ts)) == -error);
    if (error || no_buffer) return 0;
    CHECK(ts.tv_sec >= 0 && ts.tv_nsec >= 0 && ts.tv_nsec < 1000000000);
    return ts.tv_sec == 0 && ts.tv_nsec == 0;
}
#endif
