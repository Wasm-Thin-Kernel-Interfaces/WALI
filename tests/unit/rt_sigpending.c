// setup="first second"  args="first second size"
// CMD: setup="0 0" args="0 0 8"      # empty
// CMD: setup="10 0" args="10 0 8"    # blocked (SIGUSR1)
// CMD: setup="10 12" args="10 12 8"  # two_bits (SIGUSR1, SIGUSR2)
// CMD: setup="12 12" args="12 12 8"  # coalesced (SIGUSR2)
// CMD: setup="63 0" args="63 0 8"    # upper_word
// CMD: setup="10 63" args="10 63 4"  # low_only (SIGUSR1)
// CMD: setup="10 0" args="10 0 0"    # zero_size (SIGUSR1)
// CMD: setup="0 0" args="0 0 16"     # oversize

#include "test_signals.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int first = ARG(0);
    int second = ARG(1);
    sigset_t mask;
    sigemptyset(&mask);
    if (first) sigaddset(&mask, first);
    if (second) sigaddset(&mask, second);
    CHECK(sigprocmask(SIG_BLOCK, &mask, NULL) == 0);
    if (first) CHECK(kill(getpid(), first) == 0);
    if (second) CHECK(kill(getpid(), second) == 0);
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int first = ARG(1);
    int second = ARG(2);
    int size = ARG(3);
    uint64_t buf = ~0ULL, expected = 0;
    if (first) expected |= SIG_BIT(first);
    if (second) expected |= SIG_BIT(second);
    long r = result(pending(&buf, size));
    if (size > 8) return r != -EINVAL;
    if (size < 8) expected |= ~0ULL << (8 * size);
    return r != 0 || buf != expected;
}
#endif
