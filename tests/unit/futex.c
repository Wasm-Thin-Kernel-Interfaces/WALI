// args="op value nsec bits error"
// CMD: args="0 1 1000000 0 11"      # mismatch (FUTEX_WAIT, EAGAIN)
// CMD: args="0 0 1000000 0 110"     # timeout (FUTEX_WAIT, ETIMEDOUT)
// CMD: args="0 0 1000000000 0 22"   # invalid_time (FUTEX_WAIT, EINVAL)
// CMD: args="1 1 0 0 0"             # wake_idle (FUTEX_WAKE)
// CMD: args="128 1 0 0 11"          # private (FUTEX_WAIT|FUTEX_PRIVATE_FLAG, EAGAIN)
// CMD: args="10 1 0 0 22"           # empty_mask (FUTEX_WAKE_BITSET, EINVAL)
// CMD: args="10 1 0 -2147483648 0"  # high_bit (FUTEX_WAKE_BITSET, INT_MIN)
// CMD: args="9 0 1 1 110"           # past_time (FUTEX_WAIT_BITSET, ETIMEDOUT)
// CMD: args="127 0 0 0 38"          # bad_opcode (ENOSYS)

#include "test_args.h"

#ifdef __wasm__
WALI_IMPORT("SYS_futex") long futex_op(int *, int, int, const struct timespec *, int *, int);
#else
#define futex_op(...) syscall(SYS_futex, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int op = ARG(1);
    int value = ARG(2);
    int nsec = ARG(3);
    int bits = ARG(4);
    int error = ARG(5);
    int word = 0;
    struct timespec timeout = {0, nsec};
    long r = result(futex_op(&word, op, value, nsec ? &timeout : NULL, NULL, bits));
    return r != -error || word != 0;
}
