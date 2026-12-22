// args="mode"
// CMD: args="0"  # binary (TRANSFER)
// CMD: args="1"  # split_reads (SPLIT)
// CMD: args="2"  # join_writes (CONCAT)
// CMD: args="3"  # empty_eof (EOF_EMPTY)
// CMD: args="4"  # drain_eof (EOF_BUFFERED)
// CMD: args="5"  # read_writer (READ_WRONG)
// CMD: args="6"  # write_reader (WRITE_WRONG)
// CMD: args="7"  # null_output (NULL_OUT)

#include "test_args.h"

enum { TRANSFER, SPLIT, CONCAT, EOF_EMPTY, EOF_BUFFERED, READ_WRONG, WRITE_WRONG, NULL_OUT };
#ifdef __wasm__
WALI_IMPORT("SYS_pipe") long create_pipe(int *);
#elif defined(SYS_pipe)
#define create_pipe(fds) syscall(SYS_pipe, fds)
#else
#define create_pipe(fds) syscall(SYS_pipe2, fds, 0)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 2);
    int mode = ARG(1);
    int fd[2] = {-1, -1};
    char buf[5] = {0};
    const char data[] = "a\0bc";
    if (mode == NULL_OUT) return result(create_pipe(NULL)) != -EFAULT;
    CHECK(create_pipe(fd) == 0 && fd[0] >= 0 && fd[1] >= 0 && fd[0] != fd[1]);
    if (mode == READ_WRONG) return result(wali_syscall_read(fd[1], buf, 1)) != -EBADF;
    if (mode == WRITE_WRONG) return result(wali_syscall_write(fd[0], data, 1)) != -EBADF;
    if (mode == CONCAT) {
        CHECK(wali_syscall_write(fd[1], data, 1) == 1);
        CHECK(wali_syscall_write(fd[1], data + 1, 3) == 3);
    } else if (mode != EOF_EMPTY) CHECK(wali_syscall_write(fd[1], data, 4) == 4);
    if (mode == EOF_EMPTY || mode == EOF_BUFFERED) {
        CHECK(wali_syscall_close(fd[1]) == 0);
        if (mode == EOF_BUFFERED)
            CHECK(wali_syscall_read(fd[0], buf, 5) == 4 && !memcmp(buf, data, 4));
        return wali_syscall_read(fd[0], buf, 1) != 0;
    }
    int first = mode == SPLIT ? 2 : 0;
    if (first) CHECK(wali_syscall_read(fd[0], buf, first) == first);
    CHECK(wali_syscall_read(fd[0], buf + first, 5 - first) == 4 - first);
    return memcmp(buf, data, 5) != 0;
}
