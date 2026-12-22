// args="error"
// CMD: args="0"   # resources
// CMD: args="14"  # null_out (EFAULT)

#include "test_args.h"
#include <sys/sysinfo.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    struct sysinfo ref;
    CHECK(sysinfo(&ref) == 0);
    set_numeric_arg(ref.totalram * ref.mem_unit);
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_sysinfo") long query(struct sysinfo *);
#else
#define query(out) syscall(SYS_sysinfo, out)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc >= 2);
    int error = ARG(1);
    if (error) return result(query(NULL)) != -error;
    struct sysinfo info = {0};
    CHECK(argc == 3 && query(&info) == 0);
    CHECK(info.uptime >= 0 && info.procs > 0 && info.mem_unit > 0);
    CHECK(info.totalram > 0 && info.totalram * info.mem_unit == numeric_arg(argv[2]));
    return info.freeram > info.totalram || info.freeswap > info.totalswap;
}
#endif
