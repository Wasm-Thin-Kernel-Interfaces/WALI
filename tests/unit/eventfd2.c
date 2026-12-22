// args="initial flags error"
// CMD: args="3 0 0"              # defaults
// CMD: args="1 524288 0"         # cloexec (EFD_CLOEXEC)
// CMD: args="0 2048 0"           # empty (EFD_NONBLOCK)
// CMD: args="3 2048 0"           # drain (EFD_NONBLOCK)
// CMD: args="3 1 0"              # semaphore (EFD_SEMAPHORE)
// CMD: args="2 526337 0"         # combined (EFD_SEMAPHORE|EFD_CLOEXEC|EFD_NONBLOCK)
// CMD: args="4294967295 2048 0"  # overflow (UINT32_MAX, EFD_NONBLOCK)
// CMD: args="0 1024 22"          # bad_flags (O_APPEND, EINVAL)

#include "test_args.h"
#include <sys/eventfd.h>

#ifdef __wasm__
WALI_IMPORT("SYS_eventfd2") long make_event(unsigned, int);
#else
#define make_event(...) syscall(SYS_eventfd2, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    unsigned initial = ARG(1);
    int flags = ARG(2);
    int error = ARG(3);
    long fd = result(make_event(initial, flags));
    if (error) return fd != -error;
    CHECK(fd >= 0);
    CHECK(wali_syscall_fcntl(fd, F_GETFD, 0) == (flags & EFD_CLOEXEC ? FD_CLOEXEC : 0));
    uint64_t value = UINT64_MAX - 1;
    if (initial == UINT32_MAX) CHECK(result(wali_syscall_write(fd, &value, 8)) == -EAGAIN);
    int semaphore = flags & EFD_SEMAPHORE;
    unsigned reads = semaphore ? initial : !!initial;
    for (unsigned i = 0; i < reads; i++) {
        CHECK(wali_syscall_read(fd, &value, 8) == 8);
        CHECK(value == (semaphore ? 1 : initial));
    }
    if (flags & EFD_NONBLOCK) CHECK(result(wali_syscall_read(fd, &value, 8)) == -EAGAIN);
    return 0;
}
