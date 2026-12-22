#include "test_args.h"

// exec preserves the main thread's IDs. Capture the reference before the
// engine starts so a constant or an error sentinel cannot pass as a stable ID.
#ifdef WALI_TEST_WRAPPER
#define CHECK_ID(name) \
    int test_setup(int argc, char **argv) { \
        long value = syscall(SYS_##name); \
        CHECK(value >= 0); \
        set_numeric_arg(value); \
        return 0; \
    }
#else
#ifdef __wasm__
#define IMPORT_ID(name) WALI_IMPORT("SYS_" #name) long read_id(void);
#else
#define IMPORT_ID(name) static long read_id(void) { return syscall(SYS_##name); }
#endif

#define CHECK_ID(name) \
    IMPORT_ID(name) \
    int test(void) { \
        CHECK(test_init_args() == 0 && argc == 2 && *argv[1]); \
        long expected = numeric_arg(argv[1]); \
        CHECK(expected >= 0); \
        CHECK(read_id() == expected); \
        return read_id() != expected; \
    }
#endif
