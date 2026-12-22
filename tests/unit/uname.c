// args="error"
// CMD: args="0"   # fields
// CMD: args="14"  # null_out (EFAULT)

#define _GNU_SOURCE
#include "test_args.h"
#include <sys/utsname.h>

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    struct utsname ref;
    CHECK(uname(&ref) == 0);
    static char fields[512];
    snprintf(fields, sizeof(fields), "%s\n%s\n%s\n%s\n%s\n%s\n", ref.sysname, ref.nodename,
             ref.release, ref.version, ref.machine, ref.domainname);
    test_arg = fields;
    return 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_uname") long query(struct utsname *);
#else
#define query(out) syscall(SYS_uname, out)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc >= 2);
    int error = ARG(1);
    if (error) return result(query(NULL)) != -error;
    struct { struct utsname u; char guard; } buf;
    memset(&buf, '!', sizeof(buf));
    CHECK(argc == 3 && query(&buf.u) == 0 && buf.guard == '!');
    const char *fields[] = {buf.u.sysname, buf.u.nodename, buf.u.release, buf.u.version,
                            buf.u.machine, buf.u.domainname};
    const char *ref = argv[2];
    for (int i = 0; i < 6; i++) {
        size_t len = strnlen(fields[i], sizeof(buf.u.sysname));
        CHECK(len < sizeof(buf.u.sysname) && !strncmp(ref, fields[i], len) && ref[len] == '\n');
        ref += len + 1;
    }
    return *ref != 0;
}
#endif
