// setup="op registered"  args="poller op fd error"
// CMD: setup="1 0" args="46 1 42 0"     # add (POLLER, EPOLL_CTL_ADD, READER)
// CMD: setup="3 1" args="46 3 42 0"     # modify (POLLER, EPOLL_CTL_MOD, READER)
// CMD: setup="2 1" args="46 2 42 0"     # delete (POLLER, EPOLL_CTL_DEL, READER)
// CMD: setup="1 1" args="46 1 42 17"    # duplicate (POLLER, EPOLL_CTL_ADD, READER, EEXIST)
// CMD: setup="3 0" args="46 3 42 2"     # absent_mod (POLLER, EPOLL_CTL_MOD, READER, ENOENT)
// CMD: setup="2 0" args="46 2 42 2"     # absent_del (POLLER, EPOLL_CTL_DEL, READER, ENOENT)
// CMD: setup="1 0" args="46 1 47 1"     # regular (POLLER, EPOLL_CTL_ADD, REGULAR, EPERM)
// CMD: setup="1 0" args="46 1 46 22"    # self (POLLER, EPOLL_CTL_ADD, EINVAL)
// CMD: setup="1 0" args="42 1 43 22"    # not_epoll (READER, EPOLL_CTL_ADD, WRITER, EINVAL)
// CMD: setup="1 0" args="46 1 -1 9"     # invalid_fd (POLLER, EPOLL_CTL_ADD, EBADF)
// CMD: setup="-1 0" args="46 -1 42 22"  # invalid_op (POLLER, READER, EINVAL)

#include "ready_fds.h"
#include <sys/epoll.h>

enum { POLLER = 46, REGULAR };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int op = ARG(0);
    int registered = ARG(1);
    CHECK(setup_pipe(READY) == 0);
    CHECK(inherit_fd(epoll_create1(0), POLLER) == 0);
    CHECK(inherit_fd(open("file", O_RDWR | O_CREAT, 0600), REGULAR) == 0);
    if (!registered) return 0;
    struct epoll_event ev = {.events = op == EPOLL_CTL_DEL ? EPOLLIN : EPOLLOUT};
    return epoll_ctl(POLLER, EPOLL_CTL_ADD, READER, &ev);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_epoll_ctl") long control(int, int, int, struct epoll_event *);
WALI_IMPORT("SYS_epoll_pwait") long wait_event(int, struct epoll_event *, int, int, void *, int);
#else
#define wait_event(...) syscall(SYS_epoll_pwait, __VA_ARGS__)
#define control(...) syscall(SYS_epoll_ctl, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int poller = ARG(1);
    int op = ARG(2);
    int fd = ARG(3);
    int error = ARG(4);
    struct epoll_event ev = {.events = EPOLLIN, .data.u64 = UINT64_C(0x1234567887654321)};
    CHECK(result(control(poller, op, fd, op == EPOLL_CTL_DEL ? NULL : &ev)) == -error);
    if (error) return 0;
    // ADD and MOD must both make the queued byte visible with the new token.
    struct epoll_event out = {0};
    long n = wait_event(POLLER, &out, 1, 0, NULL, 0);
    if (op == EPOLL_CTL_DEL) return n != 0;
    return n != 1 || out.events != EPOLLIN || out.data.u64 != ev.data.u64;
}
#endif
