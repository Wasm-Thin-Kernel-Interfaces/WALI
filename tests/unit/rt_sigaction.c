// args="sig first second error"
// CMD: args="12 2 0 0"   # ignore (SIGUSR2, SIG_IGN, SIG_ERR)
// CMD: args="12 1 0 0"   # custom (SIGUSR2, SIG_ERR)
// CMD: args="12 2 3 0"   # reset (SIGUSR2, SIG_IGN, SIG_DFL)
// CMD: args="12 1 2 0"   # unregister (SIGUSR2, SIG_IGN)
// CMD: args="12 2 1 0"   # replace (SIGUSR2, SIG_IGN)
// CMD: args="9 1 0 22"   # uncatchable (SIGKILL, EINVAL)
// CMD: args="19 2 0 22"  # unstoppable (SIGSTOP, SIG_IGN, EINVAL)
// CMD: args="0 2 0 22"   # zero_signal (SIG_IGN, EINVAL)
// CMD: args="65 2 0 22"  # out_of_range (SIG_IGN, EINVAL)

#include "test_signals.h"

static volatile sig_atomic_t received;
static void handler(int sig) { received = sig; }

static handler_fn action(int id) {
    switch (id) {
    case 1: return handler;
    case 2: return SIG_IGN;
    case 3: return SIG_DFL;
    default: return SIG_ERR;
    }
}

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int sig = ARG(1);
    handler_fn first = action(ARG(2));
    handler_fn second = action(ARG(3));
    int error = ARG(4);
    CHECK(set_handler(sig, first, NULL, 0) == -error);
    if (error) return 0;
    if (second != SIG_ERR) {
        handler_fn old = NULL;
        CHECK(set_handler(sig, second, &old, 0) == 0 && old == first);
        if (second == SIG_DFL) {
            CHECK(set_handler(sig, SIG_IGN, &old, 0) == 0 && old == SIG_DFL);
            return 0;
        }
    }
    CHECK(fire(sig) == 0);
    handler_fn active = second != SIG_ERR ? second : first;
    return received != (active == handler ? sig : 0);
}
