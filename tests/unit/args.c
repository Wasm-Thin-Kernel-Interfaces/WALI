// CMD: args="single"
// CMD: args="ordered first second third fourth"
// CMD: args="empty '' tail"
// CMD: args="last ''"
// CMD: args="spaces '  two words  '"
// CMD: args="unicode café 東京"
// CMD: args="flags -- -x --key=value"
// CMD: args="quoted \"a'b\" 'a\"b'"
// CMD: args="repeat first second first"

#include "test_args.h"

int test(void) {
    CHECK(!test_init_args() && argc >= 2 && *argv[0]);
    const char *key = argv[1];
    if (!strcmp(key, "single")) return argc != 2;
    if (!strcmp(key, "ordered"))
        return argc != 6 || strcmp(argv[2], "first") || strcmp(argv[3], "second") ||
               strcmp(argv[4], "third") || strcmp(argv[5], "fourth");
    if (!strcmp(key, "empty")) return argc != 4 || *argv[2] || strcmp(argv[3], "tail");
    if (!strcmp(key, "last")) return argc != 3 || *argv[2];
    if (!strcmp(key, "spaces")) return argc != 3 || strcmp(argv[2], "  two words  ");
    if (!strcmp(key, "unicode")) return argc != 4 || strcmp(argv[2], "café") || strcmp(argv[3], "東京");
    if (!strcmp(key, "flags"))
        return argc != 5 || strcmp(argv[2], "--") || strcmp(argv[3], "-x") || strcmp(argv[4], "--key=value");
    if (!strcmp(key, "quoted")) return argc != 4 || strcmp(argv[2], "a'b") || strcmp(argv[3], "a\"b");
    if (!strcmp(key, "repeat"))
        return argc != 5 || strcmp(argv[2], "first") || strcmp(argv[3], "second") || strcmp(argv[4], "first");
    return -1;
}
