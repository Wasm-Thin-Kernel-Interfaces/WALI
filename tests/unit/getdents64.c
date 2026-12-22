// setup="populated"  args="fd capacity error populated"
// CMD: setup="0" args="42 512 0 0"   # empty (DIR_FD)
// CMD: setup="0" args="42 24 0 0"    # one_record (DIR_FD)
// CMD: setup="1" args="42 512 0 1"   # populated (DIR_FD)
// CMD: setup="1" args="42 48 0 1"    # paginate (DIR_FD)
// CMD: setup="0" args="42 0 22 0"    # zero (DIR_FD, EINVAL)
// CMD: setup="0" args="42 23 22 0"   # too_small (DIR_FD, EINVAL)
// CMD: setup="0" args="43 512 20 0"  # regular (FILE_FD, ENOTDIR)
// CMD: setup="0" args="-1 512 9 0"   # invalid_fd (EBADF)

#define _GNU_SOURCE
#include "test_args.h"
#include <stddef.h>

enum { DIR_FD = 42, FILE_FD };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int populated = ARG(0);
    CHECK(mkdir("dir", 0700) == 0);
    if (populated) {
        CHECK(make_file("dir/alpha", "", 0600) == 0);
        CHECK(mkdir("dir/a longer name", 0700) == 0);
        CHECK(symlink("alpha", "dir/link") == 0);
    }
    CHECK(inherit_fd(open("dir", O_RDONLY | O_DIRECTORY), DIR_FD) == 0);
    return inherit_fd(open("file", O_CREAT | O_RDWR, 0600), FILE_FD);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_getdents64") long get_entries(int, void *, unsigned);
#else
#define get_entries(...) syscall(SYS_getdents64, __VA_ARGS__)
#endif

struct entry {
    uint64_t ino, off;
    uint16_t length;
    unsigned char type;
    char name[];
};

int test(void) {
    CHECK(test_init_args() == 0 && argc == 5);
    int fd = ARG(1);
    int capacity = ARG(2);
    int error = ARG(3);
    int populated = ARG(4);
    const char *names[] = {".", "..", "alpha", "a longer name", "link"};
    unsigned count = populated ? 5 : 2, seen = 0;
    for (unsigned page = 0; page <= count; page++) {
        _Alignas(8) char buf[513];
        buf[capacity] = '#';
        long n = result(get_entries(fd, buf, capacity));
        CHECK(buf[capacity] == '#');
        if (error) return n != -error;
        CHECK(n >= 0 && n <= capacity);
        if (!n) return seen != (1u << count) - 1;
        for (long pos = 0; pos < n;) {
            const struct entry *d = (const struct entry *)(buf + pos);
            size_t header = offsetof(struct entry, name);
            CHECK(n - pos >= 24 && d->length >= 24 && !(d->length % 8));
            CHECK(d->length <= n - pos && memchr(d->name, 0, d->length - header));
            unsigned i = 0;
            while (i < count && strcmp(names[i], d->name)) i++;
            CHECK(i < count && !(seen & (1u << i)));
            seen |= 1u << i;
            pos += d->length;
        }
    }
    return -1;
}
#endif
