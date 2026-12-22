// setup="state request value"  args="fd request value error"
// CMD: setup="0 21531 0" args="42 21531 0 0"   # empty (READER, EMPTY, FIONREAD)
// CMD: setup="1 21531 5" args="42 21531 5 0"   # queued (READER, READY, FIONREAD)
// CMD: setup="3 21531 1" args="42 21531 1 0"   # after_close (READER, BUFFERED, FIONREAD)
// CMD: setup="1 21531 5" args="43 21531 5 0"   # writer_queue (WRITER, READY, FIONREAD)
// CMD: setup="0 21537 1" args="42 21537 1 0"   # nonblocking (READER, EMPTY, FIONBIO)
// CMD: setup="0 21537 0" args="42 21537 0 0"   # blocking (READER, EMPTY, FIONBIO)
// CMD: setup="0 21585 0" args="42 21585 0 0"   # cloexec (READER, EMPTY, FIOCLEX)
// CMD: setup="0 21523 0" args="42 21523 0 25"  # not_tty (READER, EMPTY, TIOCGWINSZ, ENOTTY)
// CMD: setup="0 21531 0" args="-1 21531 0 9"   # invalid_fd (EMPTY, FIONREAD, EBADF)

#include "ready_fds.h"
#include <sys/ioctl.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 3);
    int state = ARG(0);
    int request = ARG(1);
    int value = ARG(2);
    CHECK(setup_pipe(state) == 0);
    if (state == READY) CHECK(write(WRITER, "abcd", 4) == 4);
    if (request == FIONBIO && !value) return fcntl(READER, F_SETFL, O_NONBLOCK);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_ioctl") long do_ioctl(int, int, void *);
#else
#define do_ioctl(...) syscall(SYS_ioctl, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int request = ARG(2);
    int input_value = ARG(3);
    int error = ARG(4);
    int value = request == FIONBIO ? input_value : -1;
    struct winsize ws;
    void *arg = request == TIOCGWINSZ ? (void *)&ws : &value;
    CHECK(result(do_ioctl(fd, request, arg)) == -error);
    if (error) return value != -1;
    if (request == FIONREAD) return value != input_value;
    if (request == FIOCLEX) return wali_syscall_fcntl(READER, F_GETFD, 0) != FD_CLOEXEC;
    long flags = wali_syscall_fcntl(READER, F_GETFL, 0);
    return flags < 0 || !!(flags & O_NONBLOCK) != input_value;
}
#endif
