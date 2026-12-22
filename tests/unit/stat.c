// args="path error mode size links"
// CMD: args="dir/file 0 33184 4 2"      # file (S_IFREG|0640)
// CMD: args="dir/empty 0 16872 -1 0"    # directory (S_IFDIR|0750)
// CMD: args="dir/fifo 0 4480 0 1"       # fifo (S_IFIFO|0600)
// CMD: args="dir/absent 2 0 0 0"        # missing (ENOENT)
// CMD: args="dir/file/child 20 0 0 0"   # bad_component (ENOTDIR)
// CMD: args="dir/subdir/ 0 16872 -1 0"  # trailing_slash (S_IFDIR|0750)
// CMD: args="dir/loop/child 40 0 0 0"   # intermediate (ELOOP)
// CMD: args="dir/link 0 33184 4 2"      # follow (S_IFREG|0640)
// CMD: args="dir/dangling 2 0 0 0"      # dangling (ENOENT)

#include "path_fixture.h"

#ifndef WALI_TEST_WRAPPER
int test(void) {
    CHECK(test_init_args() == 0 && argc == 6);
    const char *path = argv[1];
    int error = ARG(2);
    int mode = ARG(3);
    int size = ARG(4);
    int links = ARG(5);
    struct stat st = {0};
    CHECK(result(wali_syscall_stat(path, &st)) == -error);
    if (error) return 0;
    CHECK((st.st_mode & S_IFMT) == (mode & S_IFMT));
    if (!S_ISLNK(st.st_mode)) CHECK((st.st_mode & 0777) == (mode & 0777));
    if (size >= 0) CHECK(st.st_size == size);
    if (links) CHECK(st.st_nlink == links);
    return 0;
}
#endif
