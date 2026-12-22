// args="tid sig error"
// CMD: args="1 0 0"           # exists (SELF)
// CMD: args="1 12 0"          # blocked (SELF, SIGUSR2)
// CMD: args="1 64 0"          # high_bit (SELF)
// CMD: args="2147483647 0 3"  # missing (INT_MAX, ESRCH)
// CMD: args="0 0 22"          # zero_tid (EINVAL)
// CMD: args="-1 0 22"         # negative (EINVAL)
// CMD: args="1 -1 22"         # negative_signal (SELF, EINVAL)
// CMD: args="1 65 22"         # above_max (SELF, EINVAL)

#include "test_signals.h"

enum { SELF = 1 };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    set_numeric_arg(syscall(SYS_gettid));
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGUSR2);
    sigaddset(&mask, 64);
    return sigprocmask(SIG_BLOCK, &mask, NULL);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_tkill") long send_thread(int, int);
#else
#define send_thread(...) syscall(SYS_tkill, __VA_ARGS__)
#endif
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int arg_tid = ARG(1);
    int sig = ARG(2);
    int error = ARG(3);
    int tid = arg_tid == SELF ? numeric_arg(argv[4]) : arg_tid;
    CHECK(result(send_thread(tid, sig)) == -error);
    uint64_t mask = 0;
    CHECK(pending(&mask, 8) == 0);
    return mask != (!error && sig ? SIG_BIT(sig) : 0);
}
#endif
