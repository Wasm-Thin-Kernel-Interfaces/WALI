// setup="prot file"  args="initial prot offset len file error"
// CMD: setup="1 0" args="3 1 0 4096 0 0"    # read_only (RW, PROT_READ, PAGE)
// CMD: setup="3 0" args="1 3 0 4096 0 0"    # add_write (PROT_READ, RW, PAGE)
// CMD: setup="3 0" args="0 3 0 4096 0 0"    # enable (PROT_NONE, RW, PAGE)
// CMD: setup="0 0" args="3 0 0 4096 0 0"    # restore (RW, PROT_NONE, PAGE)
// CMD: setup="3 0" args="1 3 4096 1 0 0"    # second_page (PROT_READ, RW, PAGE)
// CMD: setup="0 0" args="3 0 0 0 0 0"       # zero_length (RW, PROT_NONE)
// CMD: setup="1 0" args="3 1 1 4096 0 22"   # unaligned (RW, PROT_READ, PAGE, EINVAL)
// CMD: setup="1 0" args="3 1 -1 4096 0 12"  # unmapped (RW, PROT_READ, PAGE, ENOMEM)
// CMD: setup="3 1" args="1 3 0 4096 1 13"   # shared_file (PROT_READ, RW, PAGE, EACCES)

#include "mapping.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(argc == 2);
    int prot = ARG(0);
    int file = ARG(1);
    return file || prot != RW ? setup_mapping() : 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_mprotect") long protect(void *, size_t, int);
#else
#define protect(...) syscall(SYS_mprotect, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    int initial = ARG(1);
    int prot = ARG(2);
    int offset = ARG(3);
    int len = ARG(4);
    int file = ARG(5);
    int error = ARG(6);
    if (offset < 0) return result(protect(NULL, len, prot)) != -error;
    char *base = map_region(2 * PAGE, initial, file ? MAP_SHARED : ANON, file ? READ_ONLY : -1, 0);
    CHECK(base != MAP_FAILED);
    volatile char *p = base;
    if (initial == RW) p[0] = 'a';
    CHECK(result(protect(base + offset, len, prot)) == -error);
    if (file) return p[0] != 'A';
    // A kernel copy into a protected page returns EFAULT without a guest fault.
    if (!error && len && prot != RW)
        CHECK(result(wali_syscall_read(READ_ONLY, base, 1)) == -EFAULT);
    if (prot == PROT_NONE && len) CHECK(protect(base, PAGE, RW) == 0);
    if (initial == RW) CHECK(p[0] == 'a');
    if (prot == RW || error || !len) {
        p[offset] = 'z';
        CHECK(p[offset] == 'z');
    }
    return 0;
}
#endif
