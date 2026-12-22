#include "wali_start.c"

#ifdef __wasm__
WALI_IMPORT("SYS_sched_yield") long yield_cpu(void);
#else
#define yield_cpu() syscall(SYS_sched_yield)
#endif

int test(void) {
    return yield_cpu() != 0;
}
