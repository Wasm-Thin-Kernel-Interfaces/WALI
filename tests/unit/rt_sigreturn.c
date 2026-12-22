// Linux returns through the signal trampoline. Calling rt_sigreturn directly is invalid.
#include "test_signals.h"

static volatile sig_atomic_t calls;
static void handler(int sig) {
    if (sig == SIGUSR2) calls++;
}

int test(void) {
    uint64_t before, after;
    CHECK(change_mask(SIG_BLOCK, NULL, &before, 8) == 0);
    // WAMR reserves SIGUSR1 to interrupt blocking calls.
    CHECK(set_handler(SIGUSR2, handler, NULL, 0) == 0);
    CHECK(fire(SIGUSR2) == 0);
    CHECK(change_mask(SIG_BLOCK, NULL, &after, 8) == 0 && before == after);
    CHECK(calls == 1);
    CHECK(fire(SIGUSR2) == 0);
    CHECK(change_mask(SIG_BLOCK, NULL, &after, 8) == 0 && before == after);
    CHECK(calls == 2);
    return 0;
}
