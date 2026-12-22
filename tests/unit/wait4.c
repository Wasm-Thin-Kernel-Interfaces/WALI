// setup="mode"  args="mode"
// CMD: setup="0" args="0"  # exit_status (EXACT)
// CMD: setup="1" args="1"  # any_pid (ANY)
// CMD: setup="2" args="2"  # same_group (GROUP)
// CMD: setup="3" args="3"  # signaled (SIGNAL)
// CMD: setup="4" args="4"  # null_status (NO_STATUS)
// CMD: setup="5" args="5"  # resource_usage (USAGE)
// CMD: setup="6" args="6"  # wait_twice (REAPED)
// CMD: setup="7" args="7"  # no_child (NO_CHILD)
// CMD: setup="8" args="8"  # invalid_options (BAD_OPTIONS)

#include "test_args.h"
#include <sys/wait.h>
#include <sys/resource.h>

enum mode { EXACT, ANY, GROUP, SIGNAL, NO_STATUS, USAGE, REAPED, NO_CHILD, BAD_OPTIONS };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    enum mode mode = ARG(0);
    if (mode == NO_CHILD || mode == BAD_OPTIONS) return 0;
    // The child remains waitable after exec. Only wait4 runs in the guest.
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (pid == 0) {
        if (mode == SIGNAL) raise(SIGKILL);
        _exit(42);
    }
    set_numeric_arg(pid);
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc >= 2);
    enum mode mode = ARG(1);
    int status = -1;
    if (mode == BAD_OPTIONS || mode == NO_CHILD) {
        int invalid = mode == BAD_OPTIONS;
        long r = result(wali_syscall_wait4(-1, &status, invalid ? 0x1000 : WNOHANG, NULL));
        return r != (invalid ? -EINVAL : -ECHILD) || status != -1;
    }
    CHECK(argc == 3);
    int pid = numeric_arg(argv[2]);
    CHECK(pid > 0);
    int target = mode == ANY ? -1 : mode == GROUP ? 0 : pid;
    struct rusage usage;
    memset(&usage, 0xff, sizeof(usage));
    CHECK(wali_syscall_wait4(target, mode == NO_STATUS ? NULL : &status, 0,
                             mode == USAGE ? &usage : NULL) == pid);
    if (mode == NO_STATUS) return status != -1;
    if (mode == SIGNAL) return !WIFSIGNALED(status) || WTERMSIG(status) != SIGKILL;
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 42);
    if (mode == USAGE) CHECK(usage.ru_utime.tv_sec >= 0 && usage.ru_stime.tv_sec >= 0);
    if (mode == REAPED) CHECK(result(wali_syscall_wait4(pid, NULL, 0, NULL)) == -ECHILD);
    return 0;
}
#endif
