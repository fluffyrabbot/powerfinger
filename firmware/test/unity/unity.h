// Unity Test Framework — minimal subset for PowerFinger tests
// Full Unity: https://github.com/ThrowTheSwitch/Unity (MIT license)
//
// This is a minimal single-header implementation sufficient for our tests.
// Replace with full Unity if more features are needed.

#pragma once

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int unity_failures;
extern int unity_tests;

#define TEST_ASSERT(condition) do { \
    unity_tests++; \
    if (!(condition)) { \
        printf("  FAIL: %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        unity_failures++; \
    } \
} while(0)

#define TEST_ASSERT_TRUE(condition) TEST_ASSERT(condition)
#define TEST_ASSERT_FALSE(condition) TEST_ASSERT(!(condition))

#define TEST_ASSERT_EQUAL(expected, actual) do { \
    unity_tests++; \
    const intmax_t unity_expected = (expected); \
    const intmax_t unity_actual = (actual); \
    if (unity_expected != unity_actual) { \
        printf("  FAIL: %s:%d: expected %jd, got %jd\n", __FILE__, __LINE__, unity_expected, unity_actual); \
        unity_failures++; \
    } \
} while(0)

#define TEST_ASSERT_EQUAL_INT(expected, actual) TEST_ASSERT_EQUAL(expected, actual)

#define TEST_ASSERT_NOT_EQUAL(expected, actual) do { \
    unity_tests++; \
    const intmax_t unity_expected = (expected); \
    const intmax_t unity_actual = (actual); \
    if (unity_expected == unity_actual) { \
        printf("  FAIL: %s:%d: values should differ, both are %jd\n", __FILE__, __LINE__, unity_expected); \
        unity_failures++; \
    } \
} while(0)

#define RUN_TEST(func) do { \
    int _before = unity_failures; \
    printf("  %s...", #func); \
    func(); \
    printf("%s\n", (unity_failures == _before) ? " ok" : " FAILED"); \
} while(0)

#define UNITY_BEGIN() do { \
    unity_failures = 0; \
    unity_tests = 0; \
} while(0)

#define UNITY_END() (unity_failures)
