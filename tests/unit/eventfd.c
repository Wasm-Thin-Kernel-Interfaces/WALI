// args="initial operation value expected"
// CMD: args="4294967295 0 0 4294967295"  # unsigned_max (UINT32_MAX, READ)
// CMD: args="0 1 7 7"                    # from_zero (ADD)
// CMD: args="4294967295 1 1 4294967296"  # carry (UINT32_MAX, ADD)
// CMD: args="0 1 -2 -2"                  # max_count (ADD, UINT64_MAX-1)
// CMD: args="10 2 5 5"                   # reset (DRAIN)
// CMD: args="3 3 0 3"                    # short_read (SHORT_READ)
// CMD: args="3 4 1 3"                    # short_write (SHORT_WRITE)
// CMD: args="3 5 -1 3"                   # reserved (REJECT, UINT64_MAX)

#include "test_args.h"

enum operation { READ, ADD, DRAIN, SHORT_READ, SHORT_WRITE, REJECT };
#ifdef __wasm__
WALI_IMPORT("SYS_eventfd") long make_event(unsigned);
#elif defined(SYS_eventfd)
#define make_event(n) syscall(SYS_eventfd, n)
#else
#define make_event(n) syscall(SYS_eventfd2, n, 0)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    unsigned initial = ARG(1);
    enum operation operation = ARG(2);
    uint64_t input_value = ARG(3);
    uint64_t want = ARG(4);
    int fd = make_event(initial);
    CHECK(fd >= 0);
    uint64_t value = 0;
    if (operation == DRAIN)
        CHECK(wali_syscall_read(fd, &value, 8) == 8 && value == initial);
    if (operation == SHORT_READ)
        CHECK(result(wali_syscall_read(fd, &value, 4)) == -EINVAL);
    else if (operation != READ) {
        size_t n = operation == SHORT_WRITE ? 4 : 8;
        long expected = operation == SHORT_WRITE || operation == REJECT ? -EINVAL : 8;
        CHECK(result(wali_syscall_write(fd, &input_value, n)) == expected);
    }
    return wali_syscall_read(fd, &value, 8) != 8 || value != want;
}
