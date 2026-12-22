// setup="path error"  args="extra error"
// CMD: setup=". 0" args="0 0"      # exact
// CMD: setup=". 34" args="-1 34"   # shorter (ERANGE)
// CMD: setup=". 34" args="-2 34"   # zero (ZERO_SIZE, ERANGE)
// CMD: setup=". 0" args="16 0"     # room
// CMD: setup="/ 0" args="0 0"      # root
// CMD: setup="/ 34" args="-1 34"   # no_nul (ERANGE)
// CMD: setup="'a b' 0" args="8 0"  # spaces
// CMD: setup="café 0" args="0 0"   # unicode
// CMD: setup="gone 2" args="8 2"   # deleted (ENOENT)

#include "test_args.h"

enum { ZERO_SIZE = -2 };
#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    const char *arg_path = argv[0];
    int error = ARG(1);
    static char path[4096];
    if (strcmp(arg_path, ".") && strcmp(arg_path, "/")) CHECK(!mkdir(arg_path, 0700));
    CHECK(!chdir(arg_path) && getcwd(path, sizeof(path)));
    if (error == ENOENT) CHECK(!rmdir(path));
    test_arg = path;
    return 0;
}
#else
int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    int extra = ARG(1);
    int error = ARG(2);
    char buf[4096];
    memset(buf, '#', sizeof(buf));
    size_t n = strlen(argv[3]) + 1;
    size_t size = extra == ZERO_SIZE ? 0 : n + extra;
    CHECK(size < sizeof(buf));
    CHECK(result(wali_syscall_getcwd(buf, size)) == (error ? -error : (long)n));
    if (!error) CHECK(!memcmp(buf, argv[3], n));
    for (size_t i = error ? 0 : n; i < sizeof(buf); i++) CHECK(buf[i] == '#');
    return 0;
}
#endif
