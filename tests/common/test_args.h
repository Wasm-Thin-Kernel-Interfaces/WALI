#ifndef WALI_TEST_ARGS_H
#define WALI_TEST_ARGS_H

#include "wali_start.c"
#include <errno.h>
#include <limits.h>
#include <sys/stat.h>

#ifdef __wasm__
// A failure must not add a SYS_write dependency to the guest.
#define CHECK(condition) do { if (!(condition)) return -1; } while (0)
#else
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #condition); \
        return -1; \
    } \
} while (0)
#endif

// Decimal arguments only. Avoid pulling strtol and its libc dependencies into Wasm.
static inline long numeric_arg(const char *s) {
    int negative = *s == '-';
    if (negative) s++;
    unsigned long n = 0;
    if (!*s) goto invalid;
    for (; *s; s++) {
        unsigned digit = (unsigned)(*s - '0');
        if (digit > 9 || n > ((unsigned long)LONG_MAX + negative - digit) / 10)
            goto invalid;
        n = 10 * n + digit;
    }
    return negative ? -n : n;
invalid:
    wali_proc_exit(125);
    return 0;
}

#define ARG(i) numeric_arg(argv[i])

// CMD flag values use the WALI ABI. Linux arm64 assigns these bits differently.
#ifdef __wasm__
#define open_flags(flags) (flags)
#else
static inline int open_flags(int flags) {
    return (flags & ~(0200000 | 0400000))
        | (flags & 0200000 ? O_DIRECTORY : 0)
        | (flags & 0400000 ? O_NOFOLLOW : 0);
}
#endif

static inline char *optional_arg(char *s) {
    return !strcmp(s, "-") ? NULL : s;
}

// argv cannot contain NUL bytes. Decode literal \0 only in binary fields.
static inline size_t decode_bytes(char *s) {
    char *dst = s;
    for (char *src = s; *src; src++) {
        if (*src == '\\' && src[1] == '0') {
            *dst++ = 0;
            src++;
        } else *dst++ = *src;
    }
    *dst = 0;
    return dst - s;
}

#ifdef WALI_TEST_WRAPPER
extern char *test_arg;

static inline void set_numeric_arg(long value) {
    static char buf[32];
    snprintf(buf, sizeof(buf), "%ld", value);
    test_arg = buf;
}
#endif

// WALI returns negative errno directly. Native syscall() sets errno.
static inline long result(long value) {
#ifndef __wasm__
    if (value == -1) return -errno;
#endif
    return value;
}

#ifdef WALI_TEST_WRAPPER
static inline int inherit_fd(int fd, int target) {
    CHECK(fd >= 0);
    if (fd == target) return fcntl(fd, F_SETFD, 0);
    CHECK(dup2(fd, target) == target);
    return close(fd);
}

static inline int make_file(const char *path, const char *contents, mode_t mode) {
    int fd = open(path, O_CREAT | O_EXCL | O_WRONLY, 0600);
    CHECK(fd >= 0);
    size_t len = strlen(contents);
    CHECK(write(fd, contents, len) == (ssize_t)len);
    CHECK(fchmod(fd, mode) == 0);
    return close(fd);
}

static inline int check_file(const char *path, const char *data, size_t size) {
    char buf[128];
    int fd = open(path, O_RDONLY | O_NOFOLLOW);
    CHECK(fd >= 0 && size < sizeof(buf));
    CHECK(read(fd, buf, sizeof(buf)) == (ssize_t)size);
    CHECK(!memcmp(buf, data, size));
    return close(fd);
}
#endif
#endif
