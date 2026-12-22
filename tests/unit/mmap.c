// args="len prot flags fd offset error" cleanup="flags error"
// CMD: args="4097 3 34 -1 0 0" cleanup="34 0"    # anonymous (PAGE+1, RW, ANON)
// CMD: args="4096 3 33 -1 0 0" cleanup="33 0"    # shared_anon (PAGE, RW, MAP_SHARED|MAP_ANONYMOUS)
// CMD: args="10 1 2 43 0 0" cleanup="2 0"        # read_only (PROT_READ, MAP_PRIVATE, READ_ONLY)
// CMD: args="4096 3 2 43 0 0" cleanup="2 0"      # copy_on_write (PAGE, RW, MAP_PRIVATE, READ_ONLY)
// CMD: args="4096 3 1 42 4096 0" cleanup="1 0"   # shared_write (PAGE, RW, MAP_SHARED, BACKING)
// CMD: args="4096 3 1 43 0 13" cleanup="1 13"    # denied (PAGE, RW, MAP_SHARED, READ_ONLY, EACCES)
// CMD: args="4096 1 2 42 1 22" cleanup="2 22"    # unaligned (PAGE, PROT_READ, MAP_PRIVATE, BACKING, EINVAL)
// CMD: args="4096 1 2 -1 0 9" cleanup="2 9"      # invalid_fd (PAGE, PROT_READ, MAP_PRIVATE, EBADF)
// CMD: args="0 3 34 -1 0 22" cleanup="34 22"     # zero_length (RW, ANON, EINVAL)
// CMD: args="4096 3 32 -1 0 22" cleanup="32 22"  # no_mode (PAGE, RW, MAP_ANONYMOUS, EINVAL)

#include "mapping.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) { return setup_mapping(); }

int test_cleanup(int argc, char **argv) {
    CHECK(argc == 2);
    int flags = ARG(0);
    int error = ARG(1);
    return check_mapping('A', !error && flags == MAP_SHARED ? 'X' : 'B');
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    int len = ARG(1);
    int prot = ARG(2);
    int flags = ARG(3);
    int fd = ARG(4);
    int offset = ARG(5);
    int error = ARG(6);
    volatile char *p = map_region(len, prot, flags, fd, offset);
    if (error) {
#ifndef __wasm__
        CHECK(errno == error);
#endif
        return p != MAP_FAILED;
    }
    CHECK(p != MAP_FAILED && (uintptr_t)p % PAGE == 0);
    CHECK(p[0] == (fd < 0 ? 0 : offset ? 'B' : 'A') && p[len - 1] == 0);
    if (prot & PROT_WRITE) {
        p[0] = 'X';
        p[len - 1] = 'Z';
        CHECK(p[0] == 'X' && p[len - 1] == 'Z');
    }
    return 0;
}
#endif
