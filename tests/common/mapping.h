#ifndef WALI_MAPPING_H
#define WALI_MAPPING_H
#define _GNU_SOURCE
#include "test_args.h"
#include <sys/mman.h>

enum { PAGE = 4096, WASM_PAGE = 65536, BACKING = 42, READ_ONLY };
#define RW (PROT_READ | PROT_WRITE)
#define ANON (MAP_PRIVATE | MAP_ANONYMOUS)

#ifdef WALI_TEST_WRAPPER
static inline int setup_mapping(void) {
    CHECK(inherit_fd(open("data", O_CREAT | O_RDWR, 0600), BACKING) == 0);
    CHECK(ftruncate(BACKING, 2 * PAGE) == 0);
    CHECK(pwrite(BACKING, "A", 1, 0) == 1 && pwrite(BACKING, "B", 1, PAGE) == 1);
    return inherit_fd(open("data", O_RDONLY), READ_ONLY);
}

static inline int setup_one_fd(void) {
    CHECK(setup_mapping() == 0);
    return close(READ_ONLY);
}

static inline int check_mapping(char first, char second) {
    char buf[2];
    int fd = open("data", O_RDONLY);
    CHECK(fd >= 0 && pread(fd, buf, 1, 0) == 1 && pread(fd, buf + 1, 1, PAGE) == 1);
    CHECK(buf[0] == first && buf[1] == second);
    return close(fd);
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_mmap") long map_raw(void *, size_t, int, int, int, off_t);
WALI_IMPORT("SYS_msync") long probe_mapping(void *, size_t, int);
static inline void *map_region(size_t len, int prot, int flags, int fd, off_t offset) {
    // WALI mmap returns MAP_FAILED for all errors.
    long r = map_raw(NULL, len, prot, flags, fd, offset);
    return r < 0 ? MAP_FAILED : (void *)(uintptr_t)r;
}
#else
#define map_region(len, prot, flags, fd, off) mmap(NULL, len, prot, flags, fd, off)
#define probe_mapping(...) syscall(SYS_msync, __VA_ARGS__)
#endif

// Probe a hole without touching the unmapped memory.
static inline int page_unmapped(void *addr) {
    return result(probe_mapping(addr, PAGE, MS_ASYNC)) == -ENOMEM;
}

// Call before the first mapping. Native Linux has no Wasm memory limit.
static inline size_t mapping_capacity(size_t max_pages) {
#ifdef __wasm__
    size_t used = __builtin_wasm_memory_size(0);
    if (used >= max_pages) return 0;
    max_pages -= used;
#endif
    return max_pages * WASM_PAGE;
}
#endif
#endif
