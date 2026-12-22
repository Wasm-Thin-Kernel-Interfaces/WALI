// args="option input expected"
// CMD: args="15 wali wali"                         # simple (PR_SET_NAME)
// CMD: args="15 '' ''"                             # clear (PR_SET_NAME)
// CMD: args="15 123456789abcdef 123456789abcdef"   # exact (PR_SET_NAME)
// CMD: args="15 123456789abcdefg 123456789abcdef"  # truncate (PR_SET_NAME)
// CMD: args="15 'ab\0cd' ab"                       # embedded (PR_SET_NAME)
// CMD: args="15 - -"                               # null_in (PR_SET_NAME)
// CMD: args="16 - -"                               # null_out (PR_GET_NAME)
// CMD: args="-1 - -"                               # unknown

#include "test_args.h"
#include <sys/prctl.h>

#ifdef __wasm__
WALI_IMPORT("SYS_prctl") long control(int, unsigned long, unsigned long, unsigned long, unsigned long);
#else
#define control(...) syscall(SYS_prctl, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int option = ARG(1);
    char *input = optional_arg(argv[2]);
    const char *expected = optional_arg(argv[3]);
    if (input) decode_bytes(input);
    long r = result(control(option, (unsigned long)input, 0, 0, 0));
    // WALI returns -1 for unsupported options.
    if (option == -1) return r >= 0;
    if (!input) return r != -EFAULT;
    CHECK(r == 0);
    char buf[17];
    memset(buf, '!', sizeof(buf));
    CHECK(control(PR_GET_NAME, (unsigned long)buf, 0, 0, 0) == 0);
    CHECK(buf[15] == 0 && buf[16] == '!');
    return strcmp(buf, expected) != 0;
}
