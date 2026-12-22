// args="pid size error"
// CMD: args="0 1024 0"           # pinned (SELF, CAPACITY)
// CMD: args="1 1024 0"           # explicit (EXPLICIT, CAPACITY)
// CMD: args="0 -1 0"             # exact (SELF)
// CMD: args="0 -2 22"            # undersized (SELF, EINVAL)
// CMD: args="0 1023 22"          # unaligned (SELF, CAPACITY-1, EINVAL)
// CMD: args="0 1024 14"          # null_mask (SELF, CAPACITY, EFAULT)
// CMD: args="2147483647 1024 3"  # missing (MISSING, CAPACITY, ESRCH)
// CMD: args="-1 1024 3"          # negative (CAPACITY, ESRCH)

#define _GNU_SOURCE
#include "test_args.h"
#include <sched.h>

enum { CAPACITY = 1024, SELF = 0, EXPLICIT = 1, MISSING = INT_MAX };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    unsigned char mask[CAPACITY] = {0};
    long n = syscall(SYS_sched_getaffinity, 0, sizeof(mask), mask);
    CHECK(n > 0 && n <= CAPACITY);
    int bit = 0;
    while (bit < n * 8 && !(mask[bit / 8] & (1 << (bit % 8)))) bit++;
    CHECK(bit < n * 8);
    memset(mask, 0, sizeof(mask));
    mask[bit / 8] = 1 << (bit % 8);
    CHECK(syscall(SYS_sched_setaffinity, 0, sizeof(mask), mask) == 0);
    // Pack the reference PID, kernel mask size and CPU index into one argument.
    set_numeric_arg(((long)getpid() << 32) | (n << 16) | bit);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_sched_getaffinity") long query(int, size_t, void *);
#else
#define query(...) syscall(SYS_sched_getaffinity, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int target_pid = ARG(1);
    int length_arg = ARG(2);
    int error = ARG(3);
    long info = numeric_arg(argv[4]);
    int n = (info >> 16) & 0xffff, cpu = info & 0xffff;
    CHECK(n >= 8 && n <= CAPACITY && cpu < n * 8);
    int size = length_arg == -1 ? n : length_arg == -2 ? n - 8 : length_arg;
    int pid = target_pid == EXPLICIT ? info >> 32 : target_pid;
    unsigned char mask[CAPACITY + 1];
    memset(mask, 0xa5, sizeof(mask));
    long r = result(query(pid, size, error == EFAULT ? NULL : mask));
    CHECK(r == (error ? -error : n));
    for (int i = 0; i <= CAPACITY; i++) {
        int expected = i == cpu / 8 ? 1 << (cpu % 8) : 0;
        CHECK(mask[i] == (i < r ? expected : 0xa5));
    }
    return 0;
}
#endif
