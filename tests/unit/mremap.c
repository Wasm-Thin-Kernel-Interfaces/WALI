// args="count old_size new_size" with MREMAP_MAYMOVE
// CMD: args="1 4096 8192"          # grow by one page
// CMD: args="1 4096 2048"          # shrink within a page
// CMD: args="1 12288 4097"         # retain a partial page and discard the last page
// CMD: args="1 65536 65537"        # grow across a Wasm page boundary
// CMD: args="255 17 4097"          # grow many small live mappings
// CMD: args="3 8388608 16777216"   # grow three 8 MiB mappings to 16 MiB
// CMD: setup="1" args="close 1"    # grow a shared mapping after close
// CMD: setup="2" args="close 2"    # preserve copy-on-write after close
// CMD: args="limit 32768"          # failed growth, then an exact fit at 2 GiB

#include "mapping.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    return argc ? setup_one_fd() : 0;
}

int test_cleanup(int argc, char **argv) {
    if (!argc) return 0;
    return ARG(0) == MAP_SHARED ? check_mapping('X', 'Y') : check_mapping('A', 'B');
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_mremap") long remap_raw(void *, size_t, size_t, int, void *);
static void *resize(void *p, size_t old_len, size_t new_len) {
    long r = remap_raw(p, old_len, new_len, MREMAP_MAYMOVE, NULL);
    return r < 0 ? MAP_FAILED : (void *)(uintptr_t)r;
}
#else
#define resize(p, old_len, new_len) mremap(p, old_len, new_len, MREMAP_MAYMOVE)
#endif

static int after_close(int mode) {
    char *p = map_region(PAGE, RW, mode, BACKING, 0);
    CHECK(p != MAP_FAILED && wali_syscall_close(BACKING) == 0);
    CHECK(p[0] == 'A');
    p[0] = 'X';
    char *q = resize(p, PAGE, 2 * PAGE);
    CHECK(q != MAP_FAILED && q[0] == 'X' && q[PAGE] == 'B');
    q[PAGE] = 'Y';
    CHECK(q[PAGE] == 'Y');
    return 0;
}

static int batch(unsigned count, size_t old_len, size_t new_len) {
    unsigned char *maps[UCHAR_MAX];
    size_t kept = old_len < new_len ? old_len : new_len;
    CHECK(count && count <= UCHAR_MAX && kept > 1);
    for (unsigned i = 0; i < count; i++) {
        unsigned char *p = map_region(old_len, RW, ANON, -1, 0);
        CHECK(p != MAP_FAILED);
        for (size_t off = 0; off < kept; off += PAGE) p[off] = i + 1;
        p[kept - 1] = UCHAR_MAX - i;
        maps[i] = p;
    }
    for (unsigned i = 0; i < count; i++) {
        unsigned char *p = maps[i];
        unsigned char *q = resize(p, old_len, new_len);
        CHECK(q != MAP_FAILED && (uintptr_t)q % PAGE == 0);
        if (q != p) CHECK(page_unmapped(p));
        if (old_len > new_len && old_len - new_len >= PAGE)
            CHECK(page_unmapped(p + (old_len - 1) / PAGE * PAGE));
        if (new_len > old_len) {
            CHECK(q[old_len] == 0 && q[new_len - 1] == 0);
            q[new_len - 1] = i + 1;
        }
        maps[i] = q;
    }
    for (unsigned i = 0; i < count; i++) {
        volatile unsigned char *p = maps[i];
        for (size_t off = 0; off < kept - 1; off += PAGE) CHECK(p[off] == i + 1);
        CHECK(p[kept - 1] == UCHAR_MAX - i);
        if (new_len > old_len) CHECK(p[new_len - 1] == i + 1);
    }
    return 0;
}

static int at_limit(size_t max_pages) {
    size_t capacity = mapping_capacity(max_pages);
    CHECK(capacity > 2 * WASM_PAGE);
    // Keep the second page live so the first cannot grow in place.
    char *p = map_region(2 * PAGE, RW, ANON | MAP_NORESERVE, -1, 0);
    CHECK(p != MAP_FAILED);
    p[0] = 'A';
    p[PAGE - 1] = 'B';
    p[PAGE] = 'C';
    size_t len = capacity - 2 * PAGE;
#ifdef __wasm__
    CHECK(resize(p, PAGE, len + 1) == MAP_FAILED);
    CHECK(p[0] == 'A' && p[PAGE - 1] == 'B' && p[PAGE] == 'C');
#endif
    char *q = resize(p, PAGE, len);
    CHECK(q != MAP_FAILED && q != p && page_unmapped(p));
    CHECK(q[0] == 'A' && q[PAGE - 1] == 'B' && q[len - 1] == 0);
#ifdef __wasm__
    CHECK((uintptr_t)q + len == max_pages * WASM_PAGE);
    CHECK(__builtin_wasm_memory_size(0) == max_pages);
#endif
    q[len - 1] = 'Z';
    CHECK(q[len - 1] == 'Z' && p[PAGE] == 'C');
    return 0;
}

int test(void) {
    CHECK(test_init_args() == 0 && argc > 1);
    if (argc == 3 && !strcmp(argv[1], "close")) return after_close(ARG(2));
    if (argc == 3 && !strcmp(argv[1], "limit")) return at_limit(ARG(2));
    CHECK(argc == 4);
    return batch(ARG(1), ARG(2), ARG(3));
}
#endif
