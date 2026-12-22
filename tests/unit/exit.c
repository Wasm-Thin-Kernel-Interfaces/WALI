// CMD: args="zero"
// CMD: args="high_bit" exit=128
// CMD: args="negative" exit=255
// CMD: args="truncate" exit=7

#include "wali_start.c"

int test(void) {
    if (test_init_args() || argc != 2) return 99;
    int code;
    if (!strcmp(argv[1], "zero")) code = 0;
    else if (!strcmp(argv[1], "high_bit")) code = 128;
    else if (!strcmp(argv[1], "negative")) code = -1;
    else if (!strcmp(argv[1], "truncate")) code = 263;
    else return 99;
    wali_syscall_exit(code);
    return 99;
}
