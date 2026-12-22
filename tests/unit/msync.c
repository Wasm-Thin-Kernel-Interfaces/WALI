// args="mode offset len flags error" cleanup="mode offset len error"
// CMD: args="1 0 4096 4 0" cleanup="1 0 4096 0"       # sync (MAP_SHARED, PAGE, MS_SYNC)
// CMD: args="1 0 4096 1 0" cleanup="1 0 4096 0"       # async (MAP_SHARED, PAGE, MS_ASYNC)
// CMD: args="1 0 4096 6 0" cleanup="1 0 4096 0"       # invalidate (MAP_SHARED, PAGE, MS_SYNC|MS_INVALIDATE)
// CMD: args="2 0 4096 4 0" cleanup="2 0 4096 0"       # private (MAP_PRIVATE, PAGE, MS_SYNC)
// CMD: args="1 4096 1 4 0" cleanup="1 4096 1 0"       # partial (MAP_SHARED, PAGE, MS_SYNC)
// CMD: args="1 0 0 4 0" cleanup="1 0 0 0"             # empty (MAP_SHARED, MS_SYNC)
// CMD: args="1 1 1 4 22" cleanup="1 1 1 22"           # unaligned (MAP_SHARED, MS_SYNC, EINVAL)
// CMD: args="1 0 4096 5 22" cleanup="1 0 4096 22"     # conflict (MAP_SHARED, PAGE, MS_SYNC|MS_ASYNC, EINVAL)
// CMD: args="1 0 4096 4096 22" cleanup="1 0 4096 22"  # unknown (MAP_SHARED, PAGE, EINVAL)
// CMD: args="1 -1 4096 4 12" cleanup="1 -1 4096 12"   # unmapped (MAP_SHARED, PAGE, MS_SYNC, ENOMEM)

#include "mapping.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) { return setup_mapping(); }

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 4);
    int mode = ARG(0);
    int offset = ARG(1);
    int len = ARG(2);
    int error = ARG(3);
    if (mode == MAP_PRIVATE || error || !len) return check_mapping('A', 'B');
    return offset ? check_mapping('A', 'X') : check_mapping('X', 'B');
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_msync") long sync_data(void *, size_t, int);
#else
#define sync_data(...) syscall(SYS_msync, __VA_ARGS__)
#endif
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    int mode = ARG(1);
    int offset = ARG(2);
    int len = ARG(3);
    int flags = ARG(4);
    int error = ARG(5);
    char *p = map_region(2 * PAGE, RW, mode, BACKING, 0);
    CHECK(p != MAP_FAILED);
    if (!error && len) p[offset] = 'X';
    return result(sync_data(offset < 0 ? NULL : p + offset, len, flags)) != -error;
}
#endif
