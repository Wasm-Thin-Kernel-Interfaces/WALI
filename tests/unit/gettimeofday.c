// args="time zone"
// CMD: args="1 0"  # clock
// CMD: args="0 1"  # zone
// CMD: args="1 1"  # both
// CMD: args="0 0"  # both_null

#define _GNU_SOURCE
#include "test_args.h"
#include <sys/time.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    struct timeval reference;
    CHECK(syscall(SYS_gettimeofday, &reference, NULL) == 0);
    set_numeric_arg(reference.tv_sec);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_gettimeofday") long query(struct timeval *, struct timezone *);
#else
#define query(...) syscall(SYS_gettimeofday, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int time = ARG(1);
    int zone = ARG(2);
    struct timeval tv = {-1, -1};
    struct timezone tz = {INT_MAX, INT_MAX};
    CHECK(query(time ? &tv : NULL, zone ? &tz : NULL) == 0);
    if (time) {
        long delta = tv.tv_sec - numeric_arg(argv[3]);
        CHECK(delta >= -1 && delta <= 21 && tv.tv_usec >= 0 && tv.tv_usec < 1000000);
    }
    if (zone) CHECK(tz.tz_minuteswest != INT_MAX && tz.tz_dsttime != INT_MAX);
    return 0;
}
#endif
