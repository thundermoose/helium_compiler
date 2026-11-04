#ifndef TEST_H
#define TEST_H

#include <unistd.h>

#ifndef NTEST

typedef void (*test_body_t)(void);

void register_test(const char *name, const char *file, size_t line,
                   test_body_t test_body);

void assert_that_implementation(bool condition, const char *file, int line);

#define new_test(name)                                                        \
        static void test_body_##name(void);                                   \
        [[gnu::constructor(110)]]                                                  \
        void register_test_##name(void) {                                     \
                register_test(#name, __FILE__, __LINE__, test_body_##name);   \
        }                                                                     \
        static void test_body_##name(void)

#define assert_that(condition)                                                \
        assert_that_implementation(condition, __FILE__, __LINE__);

#else

#define new_test(name)                                                        \
        [[gnu::unused]]                                                            \
        static void test_body_##name(void)

#define assert_that(condition)

#endif

#endif
