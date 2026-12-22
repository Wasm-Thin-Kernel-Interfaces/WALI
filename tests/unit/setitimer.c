// setup="timer"  args="timer interval seconds usec error"
// CMD: setup="0" args="0 0 60 0 0"        # one_shot (ITIMER_REAL)
// CMD: setup="0" args="0 4 60 0 0"        # periodic (ITIMER_REAL)
// CMD: setup="0" args="0 0 0 0 0"         # disarm (ITIMER_REAL)
// CMD: setup="1" args="1 2 60 0 0"        # user_time (ITIMER_VIRTUAL)
// CMD: setup="2" args="2 3 60 0 0"        # profiling (ITIMER_PROF)
// CMD: setup="-1" args="-1 0 60 0 22"     # invalid (EINVAL)
// CMD: setup="0" args="0 0 -1 0 22"       # negative (ITIMER_REAL, EINVAL)
// CMD: setup="0" args="0 -1 60 0 22"      # bad_period (ITIMER_REAL, EINVAL)
// CMD: setup="0" args="0 0 0 1000000 22"  # usec_range (ITIMER_REAL, EINVAL)

#include "test_args.h"
#include <sys/time.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int timer = ARG(0);
    if (timer < 0) return 0;
    struct itimerval initial = {{7, 0}, {120, 0}};
    return setitimer(timer, &initial, NULL);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_setitimer") long change(int, const struct itimerval *, struct itimerval *);
#else
#define change(...) syscall(SYS_setitimer, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int timer = ARG(1);
    int interval = ARG(2);
    int arg_seconds = ARG(3);
    int usec = ARG(4);
    int error = ARG(5);
    struct itimerval request = {{interval, 0}, {arg_seconds, usec}};
    struct itimerval off = {0}, old = {0};
    CHECK(result(change(timer, &request, &old)) == -error);
    if (timer < 0) return 0;
    if (!error) CHECK(old.it_interval.tv_sec == 7 && old.it_value.tv_sec > 0);
    CHECK(change(timer, &off, &old) == 0);
    CHECK(old.it_interval.tv_sec == (error ? 7 : interval));
    if (!error && !arg_seconds) return old.it_value.tv_sec || old.it_value.tv_usec;
    // CPU timers can include one additional scheduler tick.
    int seconds = error ? 120 : arg_seconds;
    return old.it_value.tv_sec <= seconds - 30 || old.it_value.tv_sec > seconds + 1;
}
#endif
