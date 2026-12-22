#include "test_args.h"
#include <sys/wait.h>

static volatile int state = 7;

int test(void) {
    int pid = wali_syscall_fork();
    CHECK(pid >= 0);
    if (pid == 0) {
        CHECK(state == 7);
        state = 9;
        return 42;
    }
    int status = 0;
    CHECK(wali_syscall_wait4(pid, &status, 0, NULL) == pid);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 42);
    return state != 7;
}
