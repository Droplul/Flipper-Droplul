#pragma once
/* Tiny assert framework for the host tests (no dependencies). */
#include <stdio.h>
#include <string.h>

static int host_test_checks = 0;
static int host_test_failed = 0;

#define CHECK(cond)                                                  \
    do {                                                             \
        host_test_checks++;                                          \
        if(!(cond)) {                                                \
            host_test_failed++;                                      \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                            \
    } while(0)

#define CHECK_EQ(a, b)                                                                          \
    do {                                                                                        \
        host_test_checks++;                                                                     \
        long long _a = (long long)(a);                                                          \
        long long _b = (long long)(b);                                                          \
        if(_a != _b) {                                                                          \
            host_test_failed++;                                                                 \
            printf(                                                                             \
                "  FAIL %s:%d: %s == %s (%lld vs %lld)\n", __FILE__, __LINE__, #a, #b, _a, _b); \
        }                                                                                       \
    } while(0)

#define CHECK_STR(a, b)                                                               \
    do {                                                                              \
        host_test_checks++;                                                           \
        if(strcmp((a), (b)) != 0) {                                                   \
            host_test_failed++;                                                       \
            printf("  FAIL %s:%d: \"%s\" vs \"%s\"\n", __FILE__, __LINE__, (a), (b)); \
        }                                                                             \
    } while(0)

#define RUN(fn)                                                                \
    do {                                                                       \
        int _before = host_test_failed;                                        \
        fn();                                                                  \
        printf("%s %s\n", host_test_failed == _before ? "ok  " : "FAIL", #fn); \
    } while(0)

#define HOST_TEST_DONE()                                                      \
    do {                                                                      \
        printf("%d checks, %d failed\n", host_test_checks, host_test_failed); \
        return host_test_failed ? 1 : 0;                                      \
    } while(0)
