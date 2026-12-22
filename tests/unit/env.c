// CMD: env="WALI_TEST_KEY=hello" args="WALI_TEST_KEY hello"
// CMD: env="A=first B=second C=last" args="A first B second C last"
// CMD: env="WALI_TEST_KEY='  a b  '" args="WALI_TEST_KEY '  a b  '"
// CMD: env="WALI_TEST_KEY=a=b=c" args="WALI_TEST_KEY a=b=c"
// CMD: env="WALI_TEST_KEY=" args="WALI_TEST_KEY ''"
// CMD: env="WALI_TEST_KEY_LONG=long WALI_TEST_KEY=short" args="WALI_TEST_KEY short WALI_TEST_KEY_LONG long"
// CMD: env="WALI_TEST_KEY=café" args="WALI_TEST_KEY café"
// CMD: env="WALI_TEST_KEY=value" args="wali_test_key ___MISSING___"

#include "test_args.h"

int test(void) {
    CHECK(!test_init_args() && argc >= 3 && argc % 2 == 1);
    CHECK(!test_init_env());
    for (int i = 1; i < argc; i += 2) {
        const char *value = getenv(argv[i]);
        if (!strcmp(argv[i + 1], "___MISSING___")) CHECK(!value);
        else CHECK(value && !strcmp(value, argv[i + 1]));
    }
    return 0;
}
