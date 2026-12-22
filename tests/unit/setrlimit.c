// args="resource soft hard error"
// CMD: args="7 24 64 0"   # lower_soft (RLIMIT_NOFILE)
// CMD: args="7 64 64 0"   # raise_soft (RLIMIT_NOFILE)
// CMD: args="7 48 50 0"   # lower_hard (RLIMIT_NOFILE)
// CMD: args="7 24 32 0"   # lower_both (RLIMIT_NOFILE)
// CMD: args="7 0 64 0"    # zero_soft (RLIMIT_NOFILE)
// CMD: args="7 49 48 22"  # inverted (RLIMIT_NOFILE, EINVAL)
// CMD: args="7 0 0 14"    # null_input (RLIMIT_NOFILE, EFAULT)
// CMD: args="-1 0 0 22"   # invalid (EINVAL)

#include "test_args.h"
#include <sys/resource.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    return setrlimit(RLIMIT_NOFILE, &(struct rlimit){48, 64});
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_setrlimit") long set_limit(int, const struct rlimit *);
WALI_IMPORT("SYS_getrlimit") long get_limit(int, struct rlimit *);
#else
#define set_limit(...) syscall(SYS_setrlimit, __VA_ARGS__)
#define get_limit(...) syscall(SYS_getrlimit, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int resource = ARG(1);
    struct rlimit limits = {ARG(2), ARG(3)};
    int error = ARG(4);
    const struct rlimit *input = error == EFAULT ? NULL : &limits;
    CHECK(result(set_limit(resource, input)) == -error);
    struct rlimit current;
    CHECK(get_limit(RLIMIT_NOFILE, &current) == 0);
    return current.rlim_cur != (error ? 48 : limits.rlim_cur) ||
           current.rlim_max != (error ? 64 : limits.rlim_max);
}
#endif
