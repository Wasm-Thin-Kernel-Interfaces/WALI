// args="length flags error"
// CMD: args="0 0 0"             # empty
// CMD: args="31 0 0"            # unaligned
// CMD: args="256 0 0"           # boundary
// CMD: args="32 1 0"            # nonblock (GRND_NONBLOCK)
// CMD: args="32 2 0"            # random (GRND_RANDOM)
// CMD: args="32 4 0"            # insecure (GRND_INSECURE)
// CMD: args="32 6 22"           # conflict (GRND_RANDOM|GRND_INSECURE, EINVAL)
// CMD: args="32 2147483648 22"  # bad_flags (EINVAL)

#include "test_args.h"

#ifdef __wasm__
WALI_IMPORT("SYS_getrandom") long random_bytes(void *, size_t, unsigned);
#else
#define random_bytes(...) syscall(SYS_getrandom, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int length = ARG(1);
    unsigned flags = ARG(2);
    int error = ARG(3);
    unsigned char buf[258], original[258];
    memset(buf, 0xa5, sizeof(buf));
    memcpy(original, buf, sizeof(buf));
    long n = result(random_bytes(buf + 1, length, flags));
    if (error) return n != -error || memcmp(buf, original, sizeof(buf));
    CHECK(n == length && buf[0] == original[0]);
    CHECK(!memcmp(buf + n + 1, original + n + 1, sizeof(buf) - n - 1));
    return n && !memcmp(buf + 1, original + 1, n);
}
