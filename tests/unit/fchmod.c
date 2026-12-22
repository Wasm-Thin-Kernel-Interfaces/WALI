// args="fd mode error"  cleanup="fd mode error path"
// CMD: args="43 0 0" cleanup="43 0 0 dir/file"          # clear (FILE_FD)
// CMD: args="43 511 0" cleanup="43 511 0 dir/file"      # executable (FILE_FD, 0777)
// CMD: args="43 2541 0" cleanup="43 2541 0 dir/file"    # setuid (FILE_FD, 04755)
// CMD: args="43 1517 0" cleanup="43 1517 0 dir/file"    # setgid (FILE_FD, 02755)
// CMD: args="42 1023 0" cleanup="42 1023 0 dir"         # sticky (DIR_FD, 01777)
// CMD: args="43 16776 0" cleanup="43 16776 0 dir/file"  # type_bits (FILE_FD, S_IFDIR|0610)
// CMD: args="44 384 9" cleanup="44 384 9 dir/file"      # path_fd (LINK_FD, 0600, EBADF)
// CMD: args="-1 384 9" cleanup="-1 384 9 dir/file"      # invalid_fd (0600, EBADF)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 4);
    int fd = ARG(0);
    int mode = ARG(1);
    int error = ARG(2);
    const char *path = argv[3];
    struct stat st;
    CHECK(stat(path, &st) == 0);
    CHECK(fd == DIR_FD ? S_ISDIR(st.st_mode) : S_ISREG(st.st_mode));
    return (st.st_mode & 07777) != (error ? 0640 : (mode & 07777));
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int fd = ARG(1);
    int mode = ARG(2);
    int error = ARG(3);
    return result(wali_syscall_fchmod(fd, mode)) != -error;
}
#endif
