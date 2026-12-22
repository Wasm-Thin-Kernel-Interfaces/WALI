#include "test_args.h"

#ifdef __wasm__
WALI_IMPORT("SYS_setsid") long new_session(void);
WALI_IMPORT("SYS_getsid") long session_id(int);
#else
#define new_session() syscall(SYS_setsid)
#define session_id(pid) syscall(SYS_getsid, pid)
#endif

int test(void) {
    long previous = session_id(0);
    CHECK(previous > 0);
    long sid = new_session();
    CHECK(sid > 0 && sid != previous && session_id(0) == sid);
    CHECK(result(new_session()) == -EPERM);
    return session_id(0) != sid;
}
