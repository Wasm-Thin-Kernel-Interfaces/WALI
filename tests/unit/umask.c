// args="mask expected"
// CMD: args="0 0"      # unmasked
// CMD: args="63 63"    # owner_only (0077)
// CMD: args="511 511"  # deny_all (0777)
// CMD: args="292 292"  # read_bits (0444)
// CMD: args="146 146"  # write_bits (0222)
// CMD: args="73 73"    # exec_bits (0111)
// CMD: args="3607 23"  # special (07027, 0027)
// CMD: args="-2 510"   # negative (0776)

#include "test_args.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    umask(0123);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_umask") long set_mask(int);
#else
#define set_mask(mask) syscall(SYS_umask, mask)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int mask = ARG(1);
    int expected = ARG(2);
    CHECK(set_mask(mask) == 0123);
    return set_mask(0123) != expected;
}
#endif
