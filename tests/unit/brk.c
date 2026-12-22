#include "test_args.h"

#ifdef __wasm__
WALI_IMPORT("SYS_brk") long query(void *);
#else
#define query(addr) syscall(SYS_brk, addr)
#endif

int test(void) {
    long current = query(NULL);
#ifdef __wasm__
    // WALI explicitly implements brk as a no-op.
    CHECK(current == 0);
    return query((void *)4096) != 0;
#else
    CHECK(current > 0);
    return query((void *)current) != current;
#endif
}
