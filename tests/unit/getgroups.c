// args="size"
// CMD: args="0"      # query
// CMD: args="65536"  # list
// CMD: args="-1"     # negative
// CMD: args="1"      # one_slot

#include "test_args.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    int n = getgroups(0, NULL);
    CHECK(n >= 0);
    set_numeric_arg(n);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_getgroups") long list_groups(int, gid_t *);
#else
#define list_groups(...) syscall(SYS_getgroups, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 3);
    int size = ARG(1);
    int n = numeric_arg(argv[2]);
    CHECK(n >= 0 && n <= 65536);
    static gid_t groups[65537];
    memset(groups, 0xff, sizeof(groups));
    long r = result(list_groups(size, groups));
    // Size zero always queries the count, even for a one-group process.
    if (size && size < n) return r != -EINVAL || groups[0] != (gid_t)-1;
    CHECK(r == n);
    if (!size) return groups[0] != (gid_t)-1;
    for (int i = 0; i < n; i++) CHECK(groups[i] != (gid_t)-1);
    return groups[n] != (gid_t)-1;
}
#endif
