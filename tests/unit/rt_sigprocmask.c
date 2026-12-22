// args="initial how bits expected size error"
// CMD: args="512 0 2048 2560 8 0"                              # union_mask (SIG_BLOCK)
// CMD: args="2560 1 2048 512 8 0"                              # remove_one (SIG_UNBLOCK)
// CMD: args="512 2 2048 2048 8 0"                              # replace (SIG_SETMASK)
// CMD: args="512 2 0 0 8 0"                                    # clear (SIG_SETMASK)
// CMD: args="0 0 4611686018427387904 4611686018427387904 8 0"  # high_bit (SIG_BLOCK, signal 63)
// CMD: args="0 2 262912 512 8 0"                               # unmaskable (SIG_SETMASK, SIGKILL, SIGSTOP, SIGUSR1)
// CMD: args="512 -1 2048 512 8 22"                             # invalid_op (EINVAL)
// CMD: args="512 2 2048 512 4 22"                              # short_mask (SIG_SETMASK, EINVAL)
// CMD: args="512 2 2048 512 16 22"                             # long_mask (SIG_SETMASK, EINVAL)

#include "test_signals.h"

int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    uint64_t initial = ARG(1);
    int how = ARG(2);
    uint64_t bits = ARG(3);
    uint64_t expected = ARG(4);
    int size = ARG(5);
    int error = ARG(6);
    uint64_t old = ~0ULL, current = ~0ULL;
    CHECK(change_mask(SIG_SETMASK, &initial, NULL, 8) == 0);
    CHECK(result(change_mask(how, &bits, &old, size)) == -error);
    if (!error) CHECK(old == initial);
    // Linux ignores how for a query.
    CHECK(change_mask(-1, NULL, &current, 8) == 0);
    return current != expected;
}
