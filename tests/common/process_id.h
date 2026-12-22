#ifndef WALI_PROCESS_ID_H
#define WALI_PROCESS_ID_H
#include "test_args.h"

enum { INHERIT, NEW_GROUP, NEW_SESSION };
enum { IMPLICIT, SELF, PARENT, NEGATIVE, MISSING };

#ifdef WALI_TEST_WRAPPER
static int setup_id(int state, int which, pid_t (*query)(pid_t)) {
    if (state == NEW_GROUP) CHECK(setpgid(0, 0) == 0);
    if (state == NEW_SESSION) CHECK(setsid() == getpid());
    int target = which == SELF ? getpid() : which == PARENT ? getppid() : 0;
    int expected = query(target);
    CHECK(expected > 0);
    set_numeric_arg(((long)target << 32) | expected);
    return 0;
}
#else
static int check_id(int which, long (*query)(int)) {
    long info = numeric_arg(argv[2]);
    CHECK(info > 0);
    if (which == MISSING || which == NEGATIVE)
        return result(query(which == MISSING ? INT_MAX : -1)) != -ESRCH;
    return query(info >> 32) != (int)info;
}
#endif
#endif
