// setup="resource error"  args="resource error"
// CMD: setup="7 0" args="7 0"      # descriptors (RLIMIT_NOFILE)
// CMD: setup="3 0" args="3 0"      # stack (RLIMIT_STACK)
// CMD: setup="0 0" args="0 0"      # cpu (RLIMIT_CPU)
// CMD: setup="6 0" args="6 0"      # processes (RLIMIT_NPROC)
// CMD: setup="4 0" args="4 0"      # core (RLIMIT_CORE)
// CMD: setup="8 0" args="8 0"      # locked (RLIMIT_MEMLOCK)
// CMD: setup="7 14" args="7 14"    # null_output (RLIMIT_NOFILE, EFAULT)
// CMD: setup="16 22" args="16 22"  # past_end (RLIM_NLIMITS, EINVAL)

#include "test_args.h"
#include <sys/resource.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int resource = ARG(0);
    int error = ARG(1);
    if (error) return 0;
    struct rlimit ref;
    CHECK(getrlimit(resource, &ref) == 0);
    // Keep all 64 bits of each limit, including RLIM_INFINITY.
    static char hex[33];
    snprintf(hex, sizeof(hex), "%016lx%016lx", ref.rlim_cur, ref.rlim_max);
    test_arg = hex;
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_getrlimit") long get_limit(int, struct rlimit *);
#else
#define get_limit(...) syscall(SYS_getrlimit, __VA_ARGS__)
#endif

static uint64_t decode(const char *hex) {
    uint64_t n = 0;
    for (int i = 0; i < 16; i++)
        n = n * 16 + (hex[i] <= '9' ? hex[i] - '0' : hex[i] - 'a' + 10);
    return n;
}

int test(void) {
    CHECK(test_init_args() == 0 && argc >= 3);
    int resource = ARG(1);
    int error = ARG(2);
    struct rlimit out = {1, 2};
    CHECK(result(get_limit(resource, error == EFAULT ? NULL : &out)) == -error);
    if (error) return out.rlim_cur != 1 || out.rlim_max != 2;
    CHECK(argc == 4 && strlen(argv[3]) == 32);
    return out.rlim_cur != decode(argv[3]) || out.rlim_max != decode(argv[3] + 16);
}
#endif
