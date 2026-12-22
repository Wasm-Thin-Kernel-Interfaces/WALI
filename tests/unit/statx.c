// args="fd path flags mask error type size"
// CMD: args="42 file 0 2047 0 32768 4"         # basic (DIR_FD, BASIC, S_IFREG)
// CMD: args="42 link 0 513 0 32768 4"          # follow (DIR_FD, TYPE_SIZE, S_IFREG)
// CMD: args="42 link 256 513 0 40960 4"        # nofollow (DIR_FD, AT_SYMLINK_NOFOLLOW, TYPE_SIZE, S_IFLNK)
// CMD: args="43 '' 4096 513 0 32768 4"         # empty_path (FILE_FD, AT_EMPTY_PATH, TYPE_SIZE, S_IFREG)
// CMD: args="-100 dir/empty 0 513 0 16384 -1"  # directory (AT_FDCWD, TYPE_SIZE, S_IFDIR)
// CMD: args="42 absent 0 2047 2 0 0"           # missing (DIR_FD, BASIC, ENOENT)
// CMD: args="42 file 0 2147483648 22 0 0"      # reserved (DIR_FD, EINVAL)
// CMD: args="42 file -1 2047 22 0 0"           # bad_flags (DIR_FD, BASIC, EINVAL)
// CMD: args="-1 file 0 2047 9 0 0"             # bad_fd (BASIC, EBADF)
// CMD: args="43 file 0 2047 20 0 0"            # not_dir (FILE_FD, BASIC, ENOTDIR)
// CMD: args="42 loop 0 2047 40 0 0"            # loop (DIR_FD, BASIC, ELOOP)

#include "path_fixture.h"

// Linux statx has a fixed layout. WALI musl does not declare struct statx.
enum { BASIC = 0x7ff, TYPE_SIZE = 0x201 };
struct statx_buffer {
    uint32_t mask, block_size;
    uint64_t attributes;
    uint32_t links, uid, gid;
    uint16_t mode, pad;
    uint64_t ino, size;
    unsigned char rest[208];
};
_Static_assert(sizeof(struct statx_buffer) == 256, "Incorrect statx buffer size");

#ifndef WALI_TEST_WRAPPER
#ifdef __wasm__
WALI_IMPORT("SYS_statx") long do_statx(int, const char *, int, unsigned, void *);
#else
#define do_statx(...) syscall(SYS_statx, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 8);
    int fd = ARG(1);
    const char *path = argv[2];
    int flags = ARG(3);
    unsigned input_mask = ARG(4);
    int error = ARG(5);
    int type = ARG(6);
    int length_arg = ARG(7);
    struct statx_buffer st = {0};
    CHECK(result(do_statx(fd, path, flags, input_mask, &st)) == -error);
    if (error) return 0;
    CHECK((st.mask & TYPE_SIZE) == TYPE_SIZE && (st.mode & S_IFMT) == type);
    if (length_arg >= 0) CHECK(st.size == length_arg);
    if (input_mask == BASIC) CHECK(st.links == 2 && (st.mode & 0777) == 0640);
    return 0;
}
#endif
