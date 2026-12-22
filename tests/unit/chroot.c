// setup="error"  args="path"
// CMD: setup="0" args="root"         # directory
// CMD: setup="0" args="link"         # follow
// CMD: setup="2" args="''"           # empty (ENOENT)
// CMD: setup="2" args="missing"      # missing (ENOENT)
// CMD: setup="20" args="file"        # file (ENOTDIR)
// CMD: setup="20" args="file/child"  # component (ENOTDIR)
// CMD: setup="2" args="dangling"     # dangling (ENOENT)
// CMD: setup="40" args="loop"        # loop (ELOOP)

#define _GNU_SOURCE
#include "test_args.h"

#ifdef WALI_TEST_WRAPPER
#include <sys/wait.h>
int test_setup(int argc, char **argv) {
    CHECK(argc == 1);
    int error = ARG(0);
    CHECK(mkdir("root", 0700) == 0 && make_file("file", "", 0600) == 0);
    CHECK(symlink("root", "link") == 0 && symlink("absent", "dangling") == 0);
    CHECK(symlink("loop", "loop") == 0);
    // Probe CAP_SYS_CHROOT in a child so the wrapper can still exec the engine.
    pid_t child = fork();
    CHECK(child >= 0);
    if (!child) _exit(chroot("root") ? errno : 0);
    int status;
    CHECK(waitpid(child, &status, 0) == child && WIFEXITED(status));
    CHECK(WEXITSTATUS(status) == 0 || WEXITSTATUS(status) == EPERM);
    set_numeric_arg(error ? error : WEXITSTATUS(status));
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_chroot") long change_root(const char *);
#else
#define change_root(path) syscall(SYS_chroot, path)
#endif
int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    const char *path = argv[1];
    return result(change_root(path)) != -numeric_arg(argv[2]);
}
#endif
