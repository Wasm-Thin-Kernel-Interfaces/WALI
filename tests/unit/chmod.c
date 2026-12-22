// args="path mode error"  cleanup="mode error changed"
// CMD: args="dir/file 0 0" cleanup="0 0 dir/file"          # clear
// CMD: args="dir/file 511 0" cleanup="511 0 dir/file"      # executable (0777)
// CMD: args="dir/file 2541 0" cleanup="2541 0 dir/file"    # setuid (04755)
// CMD: args="dir/file 1517 0" cleanup="1517 0 dir/file"    # setgid (02755)
// CMD: args="dir/empty 1023 0" cleanup="1023 0 dir/empty"  # sticky (01777)
// CMD: args="dir/link 384 0" cleanup="384 0 dir/file"      # follow (0600)
// CMD: args="dir/fifo 432 0" cleanup="432 0 dir/fifo"      # fifo (0660)
// CMD: args="dir/absent 448 2" cleanup="448 2 -"           # missing (0700, ENOENT)
// CMD: args="dir/dangling 448 2" cleanup="448 2 -"         # dangling (0700, ENOENT)
// CMD: args="dir/file/child 448 20" cleanup="448 20 -"     # not_dir (0700, ENOTDIR)
// CMD: args="dir/loop 448 40" cleanup="448 40 -"           # loop (0700, ELOOP)

#include "path_fixture.h"

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 3);
    int mode = ARG(0);
    int error = ARG(1);
    const char *changed = optional_arg(argv[2]);
    struct stat st;
    CHECK(has_target("dir/link", TARGET));
    CHECK(stat(error ? "dir/file" : changed, &st) == 0);
    return (st.st_mode & 07777) != (error ? 0640 : mode);
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *path = argv[1];
    int mode = ARG(2);
    int error = ARG(3);
    return result(wali_syscall_chmod(path, mode)) != -error;
}
#endif
