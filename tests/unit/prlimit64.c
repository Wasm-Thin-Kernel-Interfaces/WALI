// args="pid resource set get soft hard error"
// CMD: args="0 7 0 1 0 0 0"     # query (SELF, RLIMIT_NOFILE)
// CMD: args="1 7 0 1 0 0 0"     # explicit (EXPLICIT, RLIMIT_NOFILE)
// CMD: args="0 7 0 0 0 0 0"     # check_only (SELF, RLIMIT_NOFILE)
// CMD: args="0 7 1 1 48 56 0"   # exchange (SELF, RLIMIT_NOFILE)
// CMD: args="0 7 1 0 64 64 0"   # raise_soft (SELF, RLIMIT_NOFILE)
// CMD: args="0 7 1 1 65 64 22"  # above_hard (SELF, RLIMIT_NOFILE, EINVAL)
// CMD: args="-1 7 0 1 0 0 3"    # missing_pid (MISSING, RLIMIT_NOFILE, ESRCH)
// CMD: args="0 -1 0 1 0 0 22"   # invalid (SELF, EINVAL)

#include "test_args.h"
#include <sys/resource.h>

enum { SELF = 0, EXPLICIT = 1, MISSING = -1 };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    set_numeric_arg(getpid());
    return setrlimit(RLIMIT_NOFILE, &(struct rlimit){52, 64});
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_prlimit64") long limits(int, int, const struct rlimit *, struct rlimit *);
#else
#define limits(...) syscall(SYS_prlimit64, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 9);
    int target_pid = ARG(1);
    int resource = ARG(2);
    int set = ARG(3);
    int get = ARG(4);
    struct rlimit new_limits = {ARG(5), ARG(6)};
    int error = ARG(7);
    int pid = target_pid == EXPLICIT ? numeric_arg(argv[8]) : target_pid;
    struct rlimit old = {1, 2};
    CHECK(result(limits(pid, resource, set ? &new_limits : NULL, get ? &old : NULL)) == -error);
    if (get && !error) CHECK(old.rlim_cur == 52 && old.rlim_max == 64);
    else CHECK(old.rlim_cur == 1 && old.rlim_max == 2);
    if (!set) return 0;
    CHECK(limits(0, RLIMIT_NOFILE, NULL, &old) == 0);
    return old.rlim_cur != (error ? 52 : new_limits.rlim_cur) ||
           old.rlim_max != (error ? 64 : new_limits.rlim_max);
}
#endif
