// args="src dst error"  cleanup="effect"
// CMD: args="dir/file dir/new 0" cleanup="1"             # move (MOVED)
// CMD: args="dir/file dir/exec 0" cleanup="2"            # replace (REPLACED)
// CMD: args="dir/file dir/hard 0" cleanup="0"            # same_inode (UNCHANGED)
// CMD: args="dir/link dir/new 0" cleanup="3"             # symlink (MOVED_LINK)
// CMD: args="dir/empty dir/new 0" cleanup="4"            # directory (MOVED_DIR)
// CMD: args="dir/absent dir/new 2" cleanup="0"           # missing (ENOENT, UNCHANGED)
// CMD: args="dir/file dir/empty 21" cleanup="0"          # file_to_dir (EISDIR, UNCHANGED)
// CMD: args="dir/empty dir/file 20" cleanup="0"          # dir_to_file (ENOTDIR, UNCHANGED)
// CMD: args="dir/empty dir/empty/nested 22" cleanup="0"  # into_self (EINVAL, UNCHANGED)
// CMD: args="dir/file dir/file/new 20" cleanup="0"       # not_dir (ENOTDIR, UNCHANGED)

#include "path_fixture.h"

enum effect { UNCHANGED, MOVED, REPLACED, MOVED_LINK, MOVED_DIR, SWAPPED };

#ifdef WALI_TEST_WRAPPER
int test_cleanup(int argc, char **argv) {
    CHECK(argc == 1);
    enum effect effect = ARG(0);
    struct stat st;
    switch (effect) {
    case MOVED: return !(missing("dir/file") && same_node("dir/new", "dir/hard"));
    case REPLACED: return !(missing("dir/file") && same_node("dir/exec", "dir/hard"));
    case MOVED_LINK: return !(missing("dir/link") && has_target("dir/new", TARGET));
    case MOVED_DIR: return !(missing("dir/empty") && !stat("dir/new", &st) && S_ISDIR(st.st_mode));
    case SWAPPED:
        CHECK(same_node("dir/exec", "dir/hard"));
        return check_file("dir/file", "script", 6);
    case UNCHANGED:
        CHECK(missing("dir/new") && same_node("dir/file", "dir/hard"));
        CHECK(!stat("dir/empty", &st) && S_ISDIR(st.st_mode));
        return check_file("dir/exec", "script", 6);
    }
    return -1;
}
#else
#ifdef __wasm__
WALI_IMPORT("SYS_rename") long do_rename(const char *, const char *);
#else
#define do_rename(...) rename(__VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 4);
    const char *src = argv[1];
    const char *dst = argv[2];
    int error = ARG(3);
    return result(do_rename(src, dst)) != -error;
}
#endif
