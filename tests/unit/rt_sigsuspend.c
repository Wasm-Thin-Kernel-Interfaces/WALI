// setup="sig mask"  args="sig mask size"
// CMD: setup="12 0" args="12 0 8"        # unblock (SIGUSR2)
// CMD: setup="12 8192" args="12 8192 8"  # keep_other (SIGUSR2, SIG_BIT(SIGALRM))
// CMD: setup="0 0" args="0 0 4"          # short_mask
// CMD: setup="0 0" args="0 0 16"         # long_mask

#include "test_signals.h"

static volatile sig_atomic_t received;
static void handler(int sig) { received = sig; }

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int sig = ARG(0);
    uint64_t input_mask = ARG(1);
    if (!sig) return 0;
    // A blocked, pending signal survives exec. No timer or helper process is needed.
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, sig);
    if (input_mask) sigaddset(&mask, SIGALRM);
    CHECK(sigprocmask(SIG_BLOCK, &mask, NULL) == 0);
    if (input_mask) CHECK(kill(getpid(), SIGALRM) == 0);
    return kill(getpid(), sig);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int sig = ARG(1);
    uint64_t mask = ARG(2);
    int size = ARG(3);
    if (sig) CHECK(set_handler(sig, handler, NULL, 0) == 0);
    long r = result(suspend_mask(&mask, size));
    if (!sig) return r != -EINVAL;
    uint64_t restored = 0;
    CHECK(change_mask(SIG_BLOCK, NULL, &restored, 8) == 0);
    if (mask) {
        uint64_t queued = 0;
        CHECK(pending(&queued, 8) == 0 && (queued & mask) == mask);
    }
    return r != -EINTR || received != sig || !(restored & SIG_BIT(sig));
}
#endif
