// args="len prot flags fd offset error" cleanup="flags error"
// CMD: args="4097 3 34 -1 0 0" cleanup="34 0"    # anonymous (PAGE+1, RW, ANON)
// CMD: args="4096 3 33 -1 0 0" cleanup="33 0"    # shared_anon (PAGE, RW, MAP_SHARED|MAP_ANONYMOUS)
// CMD: args="10 1 2 43 0 0" cleanup="2 0"        # read_only (PROT_READ, MAP_PRIVATE, READ_ONLY)
// CMD: args="4096 3 2 43 0 0" cleanup="2 0"      # copy_on_write (PAGE, RW, MAP_PRIVATE, READ_ONLY)
// CMD: args="4096 3 1 42 4096 0" cleanup="1 0"   # shared_write (PAGE, RW, MAP_SHARED, BACKING)
// CMD: args="4096 3 1 43 0 13" cleanup="1 13"    # denied (PAGE, RW, MAP_SHARED, READ_ONLY, EACCES)
// CMD: args="4096 1 2 42 1 22" cleanup="2 22"    # unaligned (PAGE, PROT_READ, MAP_PRIVATE, BACKING, EINVAL)
// CMD: args="4096 1 2 -1 0 9" cleanup="2 9"      # invalid_fd (PAGE, PROT_READ, MAP_PRIVATE, EBADF)
// CMD: args="0 3 34 -1 0 22" cleanup="34 22"     # zero_length (RW, ANON, EINVAL)
// CMD: args="4096 3 32 -1 0 22" cleanup="32 22"  # no_mode (PAGE, RW, MAP_ANONYMOUS, EINVAL)

// CMD: setup="one_fd" args="close 1" cleanup="1 0" # shared writes reach the other view and file
// CMD: setup="one_fd" args="close 2" cleanup="2 0" # private writes stay local after close
// CMD: args="batch 255 17"                         # many sub-page mappings
// CMD: args="batch 9 4097"                         # partial last pages must not overlap the next mapping
// CMD: args="batch 4 8388608"                      # four 8 MiB mappings
// CMD: args="edge"                                 # last byte of a Wasm page, then grow
// CMD: args="limit 32768"                          # max-memory in 64 KiB pages (wali.toml)

#include "mapping.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    CHECK(setup_mapping() == 0);
    if (argc && !strcmp(argv[0], "one_fd")) return close(READ_ONLY);
    return 0;
}

int test_cleanup(int argc, char **argv) {
    if (!argc) return 0;
    CHECK(argc == 2);
    int flags = ARG(0);
    int error = ARG(1);
    return check_mapping('A', !error && flags == MAP_SHARED ? 'X' : 'B');
}
#else
static int after_close(int mode) {
    volatile char *p = map_region(PAGE, RW, mode, BACKING, PAGE);
    volatile char *view = map_region(PAGE, PROT_READ, MAP_SHARED, BACKING, PAGE);
    CHECK(p != MAP_FAILED && view != MAP_FAILED);
    CHECK(wali_syscall_close(BACKING) == 0);
    CHECK(map_region(PAGE, PROT_READ, MAP_SHARED, BACKING, PAGE) == MAP_FAILED);
    CHECK(p[0] == 'B' && view[0] == 'B');
    p[0] = 'X';
    CHECK(p[0] == 'X' && view[0] == (mode == MAP_SHARED ? 'X' : 'B'));
    return 0;
}

static int batch(unsigned count, size_t len) {
    volatile unsigned char *maps[UCHAR_MAX];
    CHECK(count && count <= UCHAR_MAX && len > 1);
    for (unsigned i = 0; i < count; i++) {
        volatile unsigned char *p = map_region(len, RW, ANON, -1, 0);
        CHECK(p != MAP_FAILED && (uintptr_t)p % PAGE == 0);
        maps[i] = p;
        for (size_t off = 0; off < len - 1; off += PAGE) {
            CHECK(p[off] == 0);
            p[off] = i + 1;
        }
        CHECK(p[len - 1] == 0);
        p[len - 1] = UCHAR_MAX - i;
    }
    // Revisit every mapping after all growth to catch overlap or lost contents.
    for (unsigned i = 0; i < count; i++) {
        for (size_t off = 0; off < len - 1; off += PAGE)
            CHECK(maps[i][off] == i + 1);
        CHECK(maps[i][len - 1] == UCHAR_MAX - i);
    }
    return 0;
}

static int edge(size_t max_pages) {
    const size_t wasm_page = 65536;
    size_t len = (max_pages ? max_pages : 1) * wasm_page;
    int flags = ANON | MAP_NORESERVE;
#ifdef __wasm__
    if (max_pages) {
        size_t used = __builtin_wasm_memory_size(0) * wasm_page;
        CHECK(used < len);
        len -= used;
        // A failed request must leave room for an exact fit.
        CHECK(map_region(len + 1, RW, flags, -1, 0) == MAP_FAILED);
    }
#endif
    volatile char *p = map_region(len, RW, flags, -1, 0);
    CHECK(p != MAP_FAILED && p[0] == 0 && p[len - 1] == 0);
    p[0] = 'A';
    p[len - 1] = 'Z';
#ifdef __wasm__
    size_t pages = __builtin_wasm_memory_size(0);
    CHECK((uintptr_t)p + len == pages * wasm_page);
#endif
    volatile char *next = map_region(1, RW, ANON, -1, 0);
#ifdef __wasm__
    if (max_pages) {
        CHECK(next == MAP_FAILED && __builtin_wasm_memory_size(0) == max_pages);
    } else {
        CHECK(next != MAP_FAILED && __builtin_wasm_memory_size(0) > pages);
    }
#else
    CHECK(next != MAP_FAILED);
#endif
    if (next != MAP_FAILED) {
        CHECK(*next == 0);
        *next = 'X';
        CHECK(*next == 'X');
    }
    CHECK(p[0] == 'A' && p[len - 1] == 'Z');
    return 0;
}

int test(void) {
    CHECK(test_init_args() == 0 && argc > 1);
    if (argc == 3 && !strcmp(argv[1], "close")) return after_close(ARG(2));
    if (argc == 4 && !strcmp(argv[1], "batch")) return batch(ARG(2), ARG(3));
    if (argc == 2 && !strcmp(argv[1], "edge")) return edge(0);
    if (argc == 3 && !strcmp(argv[1], "limit")) return edge(ARG(2));
    CHECK(argc == 7);
    int len = ARG(1);
    int prot = ARG(2);
    int flags = ARG(3);
    int fd = ARG(4);
    int offset = ARG(5);
    int error = ARG(6);
    volatile char *p = map_region(len, prot, flags, fd, offset);
    if (error) {
#ifndef __wasm__
        CHECK(errno == error);
#endif
        return p != MAP_FAILED;
    }
    CHECK(p != MAP_FAILED && (uintptr_t)p % PAGE == 0);
    CHECK(p[0] == (fd < 0 ? 0 : offset ? 'B' : 'A') && p[len - 1] == 0);
    if (prot & PROT_WRITE) {
        p[0] = 'X';
        p[len - 1] = 'Z';
        CHECK(p[0] == 'X' && p[len - 1] == 'Z');
    }
    return 0;
}
#endif
