// setup="who mode"  args="who mode error"
// CMD: setup="0 0" args="0 0 0"     # process (RUSAGE_SELF, NONE)
// CMD: setup="1 0" args="1 0 0"     # thread (RUSAGE_THREAD, NONE)
// CMD: setup="-1 0" args="-1 0 0"   # no_child (RUSAGE_CHILDREN, NONE)
// CMD: setup="-1 1" args="-1 1 0"   # reaped (RUSAGE_CHILDREN, REAP)
// CMD: setup="0 2" args="0 2 0"     # faults (RUSAGE_SELF, FAULTS)
// CMD: setup="0 3" args="0 3 14"    # null_out (RUSAGE_SELF, NULL_OUT, EFAULT)
// CMD: setup="2 0" args="2 0 22"    # invalid (NONE, EINVAL)
// CMD: setup="-2 0" args="-2 0 22"  # both (NONE, EINVAL)

#define _GNU_SOURCE
#include "test_args.h"
#include <sys/resource.h>
#include <sys/wait.h>

enum { NONE, REAP, FAULTS, NULL_OUT };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int who = ARG(0);
    int mode = ARG(1);
    if (mode == FAULTS || mode == REAP) {
        pid_t child = mode == REAP ? fork() : 0;
        CHECK(child >= 0);
        if (!child) {
            static volatile char data[65536];
            for (int i = 0; i < sizeof(data); i += 4096) data[i] = 1;
            if (mode == REAP) _exit(0);
        } else {
            int status;
            CHECK(waitpid(child, &status, 0) == child && status == 0);
        }
        struct rusage ref;
        CHECK(getrusage(who, &ref) == 0 && ref.ru_minflt > 0);
        set_numeric_arg(ref.ru_minflt);
    }
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_getrusage") long query(int, struct rusage *);
#else
#define query(...) syscall(SYS_getrusage, __VA_ARGS__)
#endif
int test(void) {
    CHECK(test_init_args() == 0 && argc >= 4);
    int who = ARG(1);
    int mode = ARG(2);
    int error = ARG(3);
    struct rusage usage;
    memset(&usage, 0xff, sizeof(usage));
    CHECK(result(query(who, mode == NULL_OUT ? NULL : &usage)) == -error);
    if (error) return usage.ru_minflt != -1;
    CHECK(usage.ru_utime.tv_sec >= 0 && (unsigned long)usage.ru_utime.tv_usec < 1000000);
    CHECK(usage.ru_stime.tv_sec >= 0 && (unsigned long)usage.ru_stime.tv_usec < 1000000);
    if (mode == REAP || mode == FAULTS) {
        CHECK(argc == 5 && usage.ru_minflt >= numeric_arg(argv[4]));
        return 0;
    }
    return who == RUSAGE_CHILDREN ? usage.ru_minflt != 0 : usage.ru_minflt <= 0;
}
#endif
