// args="reset"
// CMD: args="0"  # replace
// CMD: args="1"  # clear

#include "test_args.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    set_numeric_arg(syscall(SYS_gettid));
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_set_tid_address") long set_tid(int *);
#else
#define set_tid(ptr) syscall(SYS_set_tid_address, ptr)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int reset = ARG(1);
    long tid = numeric_arg(argv[2]);
    static int a = 123, b = 456;
    CHECK(tid > 0 && set_tid(&a) == tid);
    CHECK(set_tid(reset ? NULL : &b) == tid);
    // Registration must not clear the word before thread exit.
    return a != 123 || b != 456;
}
#endif
