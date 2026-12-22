// args="flags error"
// CMD: args="0 0"        # defaults
// CMD: args="524288 0"   # cloexec (O_CLOEXEC)
// CMD: args="2048 0"     # nonblock (O_NONBLOCK)
// CMD: args="526336 0"   # combined (O_CLOEXEC|O_NONBLOCK)
// CMD: args="2 22"       # read_write (O_RDWR, EINVAL)
// CMD: args="1024 22"    # append (O_APPEND, EINVAL)
// CMD: args="524352 22"  # mixed (O_CLOEXEC|O_CREAT, EINVAL)
// CMD: args="0 14"       # null_out (EFAULT)

#define _GNU_SOURCE
#include "test_args.h"

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int requested_flags = ARG(1);
    int error = ARG(2);
    int fds[] = {-1, -1};
    CHECK(result(wali_syscall_pipe2(error == EFAULT ? NULL : fds, requested_flags)) == -error);
    if (error) return fds[0] != -1 || fds[1] != -1;
    CHECK(fds[0] >= 0 && fds[1] >= 0 && fds[0] != fds[1]);
    for (int i = 0; i < 2; i++) {
        CHECK(wali_syscall_fcntl(fds[i], F_GETFD, 0) == (requested_flags & O_CLOEXEC ? FD_CLOEXEC : 0));
        long flags = wali_syscall_fcntl(fds[i], F_GETFL, 0);
        CHECK(flags >= 0 && (flags & O_ACCMODE) == (i ? O_WRONLY : O_RDONLY));
        CHECK((flags & O_NONBLOCK) == (requested_flags & O_NONBLOCK));
    }
    return 0;
}
