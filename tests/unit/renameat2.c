// args="from src to dst flags error"  cleanup="effect"
// CMD: args="42 file 42 new 0 0" cleanup="1"             # move (DIR_FD, MOVED)
// CMD: args="42 file 42 exec 0 0" cleanup="2"            # replace (DIR_FD, REPLACED)
// CMD: args="42 file 42 hard 0 0" cleanup="0"            # same_inode (DIR_FD, UNCHANGED)
// CMD: args="42 link 42 new 0 0" cleanup="3"             # symlink (DIR_FD, MOVED_LINK)
// CMD: args="42 empty 42 new 0 0" cleanup="4"            # directory (DIR_FD, MOVED_DIR)
// CMD: args="42 absent 42 new 0 2" cleanup="0"           # missing (DIR_FD, ENOENT, UNCHANGED)
// CMD: args="42 file 42 empty 0 21" cleanup="0"          # file_to_dir (DIR_FD, EISDIR, UNCHANGED)
// CMD: args="42 empty 42 file 0 20" cleanup="0"          # dir_to_file (DIR_FD, ENOTDIR, UNCHANGED)
// CMD: args="42 empty 42 empty/nested 0 22" cleanup="0"  # into_self (DIR_FD, EINVAL, UNCHANGED)
// CMD: args="42 file 42 file/new 0 20" cleanup="0"       # not_dir (DIR_FD, ENOTDIR, UNCHANGED)
// CMD: args="42 file 42 exec 1 17" cleanup="0"           # no_replace (DIR_FD, RENAME_NOREPLACE, EEXIST, UNCHANGED)
// CMD: args="42 file 42 new 1 0" cleanup="1"             # exclusive (DIR_FD, RENAME_NOREPLACE, MOVED)
// CMD: args="42 file 42 exec 2 0" cleanup="5"            # exchange (DIR_FD, RENAME_EXCHANGE, SWAPPED)
// CMD: args="42 file 42 new 2 2" cleanup="0"             # no_partner (DIR_FD, RENAME_EXCHANGE, ENOENT, UNCHANGED)
// CMD: args="42 file 42 exec 3 22" cleanup="0"           # conflict (DIR_FD, RENAME_EXCHANGE|RENAME_NOREPLACE, EINVAL, UNCHANGED)
// CMD: args="-1 file 42 new 0 9" cleanup="0"             # bad_source (DIR_FD, EBADF, UNCHANGED)
// CMD: args="42 file -1 new 0 9" cleanup="0"             # bad_dest (DIR_FD, EBADF, UNCHANGED)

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
WALI_IMPORT("SYS_renameat2") long do_renameat2(int, const char *, int, const char *, unsigned);
#else
#define do_renameat2(...) syscall(SYS_renameat2, __VA_ARGS__)
#endif

int test(void) {
    CHECK(test_init_args() == 0 && argc == 7);
    int from = ARG(1);
    const char *src = argv[2];
    int to = ARG(3);
    const char *dst = argv[4];
    int flags = ARG(5);
    int error = ARG(6);
    return result(do_renameat2(from, src, to, dst, flags)) != -error;
}
#endif
