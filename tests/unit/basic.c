// Exercise __proc_exit through the common entry point, including status truncation.
// CMD: args="success"
// CMD: args="nonzero" exit=37
// CMD: args="high_bit" exit=128
// CMD: args="truncate" exit=2

#include "wali_start.c"

int test(void) {
    if (test_init_args() || argc != 2) return -1;
    if (!strcmp(argv[1], "success")) return 0;
    if (!strcmp(argv[1], "nonzero")) return 37;
    if (!strcmp(argv[1], "high_bit")) return 128;
    if (!strcmp(argv[1], "truncate")) return 258;
    return -1;
}
