#include <stdio.h>
#include <stdlib.h>
#include <test/test.h>

int main() {
#ifndef NDEBUG
        printf("Debug build\n");
#endif
#ifndef NTEST
        printf("Test build\n");
#endif
        printf("Dummy main\n");
}

new_test(a_test_of_the_testingsystem) {
        printf("Testing function body\n");
}

new_test(a_test_meant_to_fail) {
        assert_that(false);
}

new_test(a_test_to_fail_in_a_weird_way) {
        __builtin_trap();
}
