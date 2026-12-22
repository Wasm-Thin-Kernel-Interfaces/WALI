// args="offset length repeat error"
// CMD: args="0 12288 0 0"    # whole (3*PAGE)
// CMD: args="0 4096 0 0"     # first (PAGE)
// CMD: args="4096 4096 0 0"  # middle (PAGE)
// CMD: args="8192 4096 0 0"  # last (2*PAGE, PAGE)
// CMD: args="0 4097 0 0"     # round_up (PAGE+1)
// CMD: args="4096 4096 1 0"  # already_unmapped (PAGE)
// CMD: args="0 0 0 22"       # empty (EINVAL)
// CMD: args="1 4096 0 22"    # unaligned (PAGE, EINVAL)

#include "mapping.h"

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_munmap") long release(void *, size_t);
WALI_IMPORT("SYS_msync") long probe(void *, size_t, int);
#else
#define probe(...) syscall(SYS_msync, __VA_ARGS__)
#define release(...) syscall(SYS_munmap, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int offset = ARG(1);
    int length = ARG(2);
    int repeat = ARG(3);
    int error = ARG(4);
    char *base = map_region(3 * PAGE, RW, ANON, -1, 0);
    CHECK(base != MAP_FAILED);
    volatile char *p = base;
    for (int i = 0; i < 3; i++) p[i * PAGE] = 'a' + i;
    CHECK(result(release(base + offset, length)) == -error);
    if (repeat) CHECK(release(base + offset, length) == 0);
    for (int i = 0; i < 3; i++) {
        int pos = i * PAGE;
        if (error || pos < offset || pos >= offset + length)
            CHECK(p[pos] == 'a' + i);
        else
            CHECK(result(probe(base + pos, PAGE, MS_ASYNC)) == -ENOMEM);
    }
    return 0;
}
#endif
