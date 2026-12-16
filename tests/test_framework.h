#ifndef TEKNOTEL_TEST_FRAMEWORK_H
#define TEKNOTEL_TEST_FRAMEWORK_H

#include <stdio.h>

static int g_tests_run = 0;
static int g_tests_failed = 0;
static int g_current_test_failed = 0;

#define ASSERT_TRUE(cond) do {                                                 \
    if (!(cond)) {                                                             \
        printf("  FAIL [%s:%d]: expected true: %s\n", __FILE__, __LINE__, #cond); \
        g_current_test_failed = 1;                                             \
        return;                                                                \
    }                                                                          \
} while (0)

#define ASSERT_EQ(expected, actual) do {                                       \
    long long _e = (long long)(expected);                                      \
    long long _a = (long long)(actual);                                        \
    if (_e != _a) {                                                            \
        printf("  FAIL [%s:%d]: expected %lld, got %lld (%s)\n",               \
               __FILE__, __LINE__, _e, _a, #actual);                           \
        g_current_test_failed = 1;                                             \
        return;                                                                \
    }                                                                          \
} while (0)

#define RUN_TEST(fn) do {                                                      \
    g_tests_run++;                                                             \
    g_current_test_failed = 0;                                                 \
    fn();                                                                      \
    if (g_current_test_failed) {                                               \
        g_tests_failed++;                                                      \
        printf("[FAIL] %s\n", #fn);                                            \
    } else {                                                                   \
        printf("[PASS] %s\n", #fn);                                            \
    }                                                                          \
} while (0)

#endif /* TEKNOTEL_TEST_FRAMEWORK_H */
