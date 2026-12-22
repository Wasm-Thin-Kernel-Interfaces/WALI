// args="size flags error initial"
// CMD: args="65536 0 0 0"   # install (SIZE)
// CMD: args="65536 0 0 1"   # replace (SIZE)
// CMD: args="0 2 0 1"       # clear (SS_DISABLE)
// CMD: args="0 2 0 0"       # inactive (SS_DISABLE)
// CMD: args="1 0 12 1"      # too_small (ENOMEM)
// CMD: args="0 0 12 0"      # empty (ENOMEM)
// CMD: args="65536 4 22 1"  # bad_flags (SIZE, EINVAL)
// CMD: args="65536 3 22 0"  # conflict (SIZE, SS_ONSTACK|SS_DISABLE, EINVAL)

#include "test_args.h"

enum { SIZE = 65536 };
#ifdef __wasm__
WALI_IMPORT("SYS_sigaltstack") long change(const stack_t *, stack_t *);
#else
#define change(...) syscall(SYS_sigaltstack, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int size = ARG(1);
    int flags = ARG(2);
    int error = ARG(3);
    int initial = ARG(4);
    static char first[SIZE], second[SIZE];
    stack_t original = {.ss_sp = first, .ss_size = SIZE};
    stack_t request = {.ss_sp = second, .ss_size = size, .ss_flags = flags};
    stack_t old = {0}, current = {0}, off = {.ss_flags = SS_DISABLE};
    CHECK(change(initial ? &original : &off, NULL) == 0);
    CHECK(result(change(&request, &old)) == -error);
    if (!error) {
        if (initial) CHECK(old.ss_sp == first && old.ss_size == SIZE);
        else CHECK(old.ss_flags & SS_DISABLE);
    }
    CHECK(change(NULL, &current) == 0);
    if (error ? !initial : flags == SS_DISABLE)
        return !(current.ss_flags & SS_DISABLE);
    CHECK(current.ss_flags == 0 && current.ss_size == SIZE);
    return current.ss_sp != (error ? first : second);
}
