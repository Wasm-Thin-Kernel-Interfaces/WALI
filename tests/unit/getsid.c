// setup="state target"  args="target"
// CMD: setup="0 0" args="0"  # inherited (INHERIT, IMPLICIT)
// CMD: setup="0 1" args="1"  # explicit (INHERIT, SELF)
// CMD: setup="0 2" args="2"  # parent (INHERIT, PARENT)
// CMD: setup="2 0" args="0"  # leader (NEW_SESSION, IMPLICIT)
// CMD: setup="2 1" args="1"  # leader_pid (NEW_SESSION, SELF)
// CMD: setup="2 2" args="2"  # outside (NEW_SESSION, PARENT)
// CMD: setup="0 3" args="3"  # negative (INHERIT, NEGATIVE)
// CMD: setup="0 4" args="4"  # missing (INHERIT, MISSING)

#include "process_id.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int state = ARG(0);
    int target = ARG(1);
    return setup_id(state, target, getsid);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_getsid") long query(int);
#else
static long query(int pid) { return syscall(SYS_getsid, pid); }
#endif
int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int target = ARG(1);
    return check_id(target, query);
}
#endif
