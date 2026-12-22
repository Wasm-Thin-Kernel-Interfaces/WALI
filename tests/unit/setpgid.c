// setup="session"  args="target group error"
// CMD: setup="0" args="0 0 0"   # leader (ZERO)
// CMD: setup="0" args="1 1 0"   # explicit (SELF)
// CMD: setup="0" args="0 2 0"   # same (ZERO, CURRENT)
// CMD: setup="0" args="3 0 3"   # parent (PARENT, ZERO, ESRCH)
// CMD: setup="0" args="4 0 3"   # missing (MISSING, ZERO, ESRCH)
// CMD: setup="0" args="0 4 1"   # no_group (ZERO, MISSING, EPERM)
// CMD: setup="0" args="0 5 22"  # bad_group (ZERO, NEGATIVE, EINVAL)
// CMD: setup="1" args="0 0 1"   # new_session (ZERO, EPERM)

#include "test_args.h"

enum { ZERO, SELF, CURRENT, PARENT, MISSING, NEGATIVE };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int session = ARG(0);
    if (session) CHECK(setsid() == getpid());
    set_numeric_arg(((long)getpid() << 32) | getppid());
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_setpgid") long change(int, int);
WALI_IMPORT("SYS_getpgid") long group_id(int);
#else
#define change(...) syscall(SYS_setpgid, __VA_ARGS__)
#define group_id(pid) syscall(SYS_getpgid, pid)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int target = ARG(1);
    int group = ARG(2);
    int error = ARG(3);
    long info = numeric_arg(argv[4]);
    int self = info >> 32, parent = (int)info, before = group_id(0);
    CHECK(before > 0 && self > 0 && parent > 0);
    int ids[] = {0, self, before, parent, INT_MAX, -1};
    CHECK(result(change(ids[target], ids[group])) == -error);
    return group_id(0) != (error || group == CURRENT ? before : self);
}
#endif
