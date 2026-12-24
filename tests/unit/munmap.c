// args="offset length repeat error"
// CMD: args="0 12288 0 0"    # whole (3*PAGE)
// CMD: args="0 4096 0 0"     # first (PAGE)
// CMD: args="4096 4096 0 0"  # middle (PAGE)
// CMD: args="8192 4096 0 0"  # last (2*PAGE, PAGE)
// CMD: args="0 4097 0 0"     # round_up (PAGE+1)
// CMD: args="4096 4096 1 0"  # already_unmapped (PAGE)
// CMD: args="0 0 0 22"       # empty (EINVAL)
// CMD: args="1 4096 0 22"    # unaligned (PAGE, EINVAL)

// CMD: setup="file" args="close" # unmap a shared page after closing the last FD
// CMD: args="hole"               # unmap a range with a hole in the middle
// CMD: args="batch 255 17"       # release alternate sub-page mappings
// CMD: args="batch 9 4097"       # each partial last page must also disappear
// CMD: args="batch 4 8388608"    # release large mappings out of order
// CMD: args="limit 32768"        # reclaim and reuse the last page at 2 GiB

#include "mapping.h"

#ifdef WALI_TEST_WRAPPER
int test_setup(int argc, char **argv) {
    return argc ? setup_one_fd() : 0;
}

int test_cleanup(int argc, char **argv) {
    return argc ? check_mapping('X', 'Y') : 0;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_munmap") long release(void *, size_t);
#else
#define release(...) syscall(SYS_munmap, __VA_ARGS__)
#endif

static int after_close(void) {
    char *p = map_region(2 * PAGE, RW, MAP_SHARED, BACKING, 0);
    CHECK(p != MAP_FAILED && wali_syscall_close(BACKING) == 0);
    p[0] = 'X';
    CHECK(release(p, PAGE) == 0 && page_unmapped(p));
    CHECK(p[PAGE] == 'B');
    p[PAGE] = 'Y';
    CHECK(release(p + PAGE, PAGE) == 0 && page_unmapped(p + PAGE));
    return 0;
}

static int across_hole(void) {
    char *p = map_region(5 * PAGE, RW, ANON, -1, 0);
    CHECK(p != MAP_FAILED);
    p[0] = 'A';
    p[5 * PAGE - 1] = 'Z';
    CHECK(release(p + 2 * PAGE, PAGE) == 0 && page_unmapped(p + 2 * PAGE));
    CHECK(release(p + PAGE, 3 * PAGE) == 0);
    for (int i = 1; i <= 3; i++) CHECK(page_unmapped(p + i * PAGE));
    CHECK(p[0] == 'A' && p[5 * PAGE - 1] == 'Z');
    return 0;
}

static int batch(unsigned count, size_t len) {
    unsigned char *maps[UCHAR_MAX];
    CHECK(count && count <= UCHAR_MAX && len > 1);
    for (unsigned i = 0; i < count; i++) {
        maps[i] = map_region(len, RW, ANON, -1, 0);
        CHECK(maps[i] != MAP_FAILED);
        maps[i][0] = i + 1;
        maps[i][len - 1] = UCHAR_MAX - i;
    }
    // Leave every other mapping live, then verify it before releasing it.
    for (unsigned start = 0; start < 2; start++) {
        for (unsigned i = start; i < count; i += 2) {
            unsigned char *p = maps[i];
            CHECK(p[0] == i + 1 && p[len - 1] == UCHAR_MAX - i);
            CHECK(release(p, len) == 0);
            for (size_t off = 0; off < len; off += PAGE)
                CHECK(page_unmapped(p + off));
        }
    }
    return 0;
}

static int at_limit(size_t max_pages) {
    size_t len = mapping_capacity(max_pages);
    CHECK(len >= 2 * PAGE);
    char *p = map_region(len, RW, ANON | MAP_NORESERVE, -1, 0);
    CHECK(p != MAP_FAILED);
    char *last = p + len - PAGE;
    last[-1] = 'A';
    last[0] = 'B';
    last[PAGE - 1] = 'Z';
    CHECK(release(last, 1) == 0 && page_unmapped(last));
    char *fresh = map_region(PAGE, RW, ANON, -1, 0);
    CHECK(fresh != MAP_FAILED && fresh[0] == 0 && fresh[PAGE - 1] == 0);
#ifdef __wasm__
    CHECK(fresh == last && __builtin_wasm_memory_size(0) == max_pages);
#endif
    fresh[PAGE - 1] = 'X';
    CHECK(fresh[PAGE - 1] == 'X' && last[-1] == 'A');
    return 0;
}

int test(void) {
    CHECK(test_init_args() == 0 && argc > 1);
    if (argc == 2 && !strcmp(argv[1], "close")) return after_close();
    if (argc == 2 && !strcmp(argv[1], "hole")) return across_hole();
    if (argc == 4 && !strcmp(argv[1], "batch")) return batch(ARG(2), ARG(3));
    if (argc == 3 && !strcmp(argv[1], "limit")) return at_limit(ARG(2));
    CHECK(argc == 5);
    int offset = ARG(1);
    int length = ARG(2);
    int repeat = ARG(3);
    int error = ARG(4);
    char *base = map_region(3 * PAGE, RW, ANON, -1, 0);
    CHECK(base != MAP_FAILED);
    volatile char *p = base;
    for (int i = 0; i < 3; i++) p[i * PAGE] = 'a' + i;
    CHECK(result(release(base + offset, length)) == -error);
    if (repeat) CHECK(release(base + offset, length) == 0);
    for (int i = 0; i < 3; i++) {
        int pos = i * PAGE;
        if (error || pos < offset || pos >= offset + length)
            CHECK(p[pos] == 'a' + i);
        else
            CHECK(page_unmapped(base + pos));
    }
    return 0;
}
#endif
