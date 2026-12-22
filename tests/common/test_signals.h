#ifndef WALI_TEST_SIGNALS_H
#define WALI_TEST_SIGNALS_H

#include "test_args.h"

#define SIG_BIT(sig) (UINT64_C(1) << ((sig) - 1))
typedef void (*handler_fn)(int);

#ifdef __wasm__
// WALI uses the packed kernel layout from musl, including a 32-bit restorer.
struct __attribute__((packed)) action {
    handler_fn handler;
    unsigned long flags;
    void (*restorer)(void);
    uint64_t mask;
};
_Static_assert(sizeof(struct action) == 24, "Incorrect WALI signal action size");
WALI_IMPORT("SYS_kill") long send_signal(int, int);
WALI_IMPORT("SYS_getpid") long self_pid(void);
WALI_IMPORT("SYS_rt_sigprocmask") long change_mask(int, const uint64_t *, uint64_t *, size_t);
WALI_IMPORT("SYS_rt_sigpending") long pending(uint64_t *, size_t);
WALI_IMPORT("SYS_rt_sigsuspend") long suspend_mask(const uint64_t *, size_t);
#else
#define send_signal kill
#define self_pid getpid
#define change_mask(...) syscall(SYS_rt_sigprocmask, __VA_ARGS__)
#define pending(...) syscall(SYS_rt_sigpending, __VA_ARGS__)
#define suspend_mask(...) syscall(SYS_rt_sigsuspend, __VA_ARGS__)
#endif

static inline long set_handler(int sig, handler_fn fn, handler_fn *old, int flags) {
#ifdef __wasm__
    struct action act = { .handler = fn, .flags = flags | SA_RESTORER };
    struct action prev = {0};
    long r = wali_syscall_rt_sigaction(sig, &act, old ? &prev : NULL, sizeof(uint64_t));
    if (old) *old = prev.handler;
#else
    // libc supplies the architecture-specific signal trampoline.
    struct sigaction act = { .sa_handler = fn, .sa_flags = flags }, prev = {0};
    long r = sigaction(sig, &act, old ? &prev : NULL);
    if (old) *old = prev.sa_handler;
#endif
    return result(r);
}

static inline int fire(int sig) {
    CHECK(send_signal(self_pid(), sig) == 0);
    // WAMR dispatches a pending handler at the next syscall.
    return send_signal(self_pid(), 0);
}
#endif
