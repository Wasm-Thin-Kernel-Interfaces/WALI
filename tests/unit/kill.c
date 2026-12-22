// setup="target"  args="target sig error"
// CMD: setup="1" args="1 0 0"                      # exists (SELF)
// CMD: setup="0" args="0 0 0"                      # group (GROUP)
// CMD: setup="-2" args="-2 0 0"                    # by_pgid (OWN_GROUP)
// CMD: setup="1" args="1 12 0"                     # blocked (SELF, SIGUSR2)
// CMD: setup="1" args="1 63 0"                     # upper_word (SELF)
// CMD: setup="2147483647" args="2147483647 0 3"    # missing (INT_MAX, ESRCH)
// CMD: setup="-2147483647" args="-2147483647 0 3"  # no_group (-INT_MAX, ESRCH)
// CMD: setup="1" args="1 -1 22"                    # negative (SELF, EINVAL)
// CMD: setup="1" args="1 65 22"                    # above_max (SELF, EINVAL)

#include "test_signals.h"

enum { SELF = 1, GROUP = 0, OWN_GROUP = -2 };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int target = ARG(0);
    if (target == GROUP || target == OWN_GROUP) CHECK(setpgid(0, 0) == 0);
    set_numeric_arg(getpid());
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGUSR2);
    sigaddset(&mask, 63);
    return sigprocmask(SIG_BLOCK, &mask, NULL);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int target = ARG(1);
    int sig = ARG(2);
    int error = ARG(3);
    int self = numeric_arg(argv[4]);
    CHECK(self > 0);
    int pid = target == SELF ? self : target == OWN_GROUP ? -self : target;
    CHECK(result(send_signal(pid, sig)) == -error);
    uint64_t mask = 0;
    CHECK(pending(&mask, 8) == 0);
    return mask != (!error && sig ? SIG_BIT(sig) : 0);
}
#endif
