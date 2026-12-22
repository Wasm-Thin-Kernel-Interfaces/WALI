// args="offset length advice error"
// CMD: args="0 4096 0 0"    # normal (PAGE, MADV_NORMAL)
// CMD: args="0 4096 1 0"    # random (PAGE, MADV_RANDOM)
// CMD: args="0 4096 2 0"    # sequential (PAGE, MADV_SEQUENTIAL)
// CMD: args="0 4096 3 0"    # willneed (PAGE, MADV_WILLNEED)
// CMD: args="4096 1 4 0"    # discard (PAGE, MADV_DONTNEED)
// CMD: args="4096 0 4 0"    # empty (PAGE, MADV_DONTNEED)
// CMD: args="1 4096 4 22"   # unaligned (PAGE, MADV_DONTNEED, EINVAL)
// CMD: args="0 4096 -1 22"  # unknown (PAGE, EINVAL)

#include "mapping.h"

#ifdef __wasm__
WALI_IMPORT("SYS_madvise") long advise(void *, size_t, int);
#else
#define advise(...) syscall(SYS_madvise, __VA_ARGS__)
#endif

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int offset = ARG(1);
    int length = ARG(2);
    int advice = ARG(3);
    int error = ARG(4);
    char *base = map_region(2 * PAGE, RW, ANON, -1, 0);
    CHECK(base != MAP_FAILED);
    volatile char *p = base;
    p[0] = 'A';
    p[PAGE] = 'B';
    p[2 * PAGE - 1] = 'C';
    CHECK(result(advise(base + offset, length, advice)) == -error);
    CHECK(p[0] == 'A');
    // DONTNEED discards the entire page even for a one-byte range.
    if (advice == MADV_DONTNEED && length && !error)
        return p[PAGE] || p[2 * PAGE - 1];
    return p[PAGE] != 'B' || p[2 * PAGE - 1] != 'C';
}
#endif
