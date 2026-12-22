#ifndef SMARTPORTFOLIO_TEST_COMMON_H
#define SMARTPORTFOLIO_TEST_COMMON_H

#include "core/memory_tracker.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int g_tests_run = 0;
static int g_tests_failed = 0;

#define ASSERT_TRUE(cond) do { \
    g_tests_run++; \
    if (!(cond)) { \
        fprintf(stderr, "[FAIL] %s:%d: condition failed: %s\n", __FILE__, __LINE__, #cond); \
        g_tests_failed++; \
        return; \
    } \
} while (0)

#define ASSERT_EQ_INT(a, b) do { \
    g_tests_run++; \
    long long _va = (long long)(a); \
    long long _vb = (long long)(b); \
    if (_va != _vb) { \
        fprintf(stderr, "[FAIL] %s:%d: expected %lld == %lld (%s == %s)\n", \
                __FILE__, __LINE__, _va, _vb, #a, #b); \
        g_tests_failed++; \
        return; \
    } \
} while (0)

#define ASSERT_NEAR(a, b, eps) do { \
    g_tests_run++; \
    double _va = (double)(a); \
    double _vb = (double)(b); \
    if (fabs(_va - _vb) > (eps)) { \
        fprintf(stderr, "[FAIL] %s:%d: expected %.6f ~= %.6f (eps=%.1e)\n", \
                __FILE__, __LINE__, _va, _vb, (double)(eps)); \
        g_tests_failed++; \
        return; \
    } \
} while (0)

#define ASSERT_NO_AUX_LEAK() do { \
    SpMemStats _ms = sp_mem_get_stats(); \
    ASSERT_EQ_INT(_ms.current_bytes, 0); \
} while (0)

#define RUN_TEST(fn) do { \
    int _before = g_tests_failed; \
    fn(); \
    if (g_tests_failed == _before) { \
        printf("  [PASS] %s\n", #fn); \
    } \
} while (0)

#define TEST_SUMMARY(suite) do { \
    printf("[%s] Assertions: %d, Failures: %d\n", (suite), g_tests_run, g_tests_failed); \
    return (g_tests_failed == 0) ? 0 : 1; \
} while (0)

#endif /* SMARTPORTFOLIO_TEST_COMMON_H */
