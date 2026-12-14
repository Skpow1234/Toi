/*
 * Tiny self-written test helper for Toi (no external framework).
 *
 * A test file defines cases with TEST(name) { ... } and lists them in main():
 *
 *     int main(int argc, char **argv)
 *     {
 *         static const tt_case cases[] = { TT_CASE(first), TT_CASE(second) };
 *         return tt_main("test_x", cases, sizeof cases / sizeof cases[0], argc, argv);
 *     }
 *
 * With no argument every case runs; with a case name only that one runs. CMake registers
 * every TEST() of a file as its own CTest test by scanning the source, so each case is a
 * separate CTest entry. A case fails when any TT_CHECK* in it fails.
 */
#ifndef TOI_TEST_H
#define TOI_TEST_H

#include "chakai_fake.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    void (*fn)(void);
} tt_case;

static int tt_failures = 0; /* failed checks in the running case */

#define TEST(name) static void name(void)
#define TT_CASE(name) { #name, name }

#define TT_CHECK(cond) \
    do { \
        if (!(cond)) { \
            tt_failures++; \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

#define TT_CHECK_EQ(actual, expected) \
    do { \
        long long tt_a = (long long)(actual); \
        long long tt_e = (long long)(expected); \
        if (tt_a != tt_e) { \
            tt_failures++; \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s == %s (got %lld, expected %lld)\n", \
                    __FILE__, __LINE__, #actual, #expected, tt_a, tt_e); \
        } \
    } while (0)

/* Compare two strings; on a mismatch print both with ESC shown as \e. */
#define TT_CHECK_STR(actual, expected) \
    do { \
        const char *tt_sa = (actual); \
        const char *tt_se = (expected); \
        if (tt_sa == NULL || strcmp(tt_sa, tt_se) != 0) { \
            char tt_va[4096]; \
            char tt_ve[4096]; \
            tt_failures++; \
            cf_visible(tt_sa, tt_va, sizeof tt_va); \
            cf_visible(tt_se, tt_ve, sizeof tt_ve); \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s\n   got:      %s\n   expected: %s\n", \
                    __FILE__, __LINE__, #actual, tt_va, tt_ve); \
        } \
    } while (0)

#define ESC "\x1b"

static inline int tt_run_case(const tt_case *c)
{
    tt_failures = 0;
    c->fn();
    if (tt_failures != 0) {
        printf("[FAIL] %s (%d failed checks)\n", c->name, tt_failures);
        return 1;
    }
    printf("[ OK ] %s\n", c->name);
    return 0;
}

static inline int tt_main(const char *suite, const tt_case *cases, size_t n, int argc, char **argv)
{
    size_t i;
    int failed = 0;

    if (argc > 1) {
        for (i = 0; i < n; i++) {
            if (strcmp(cases[i].name, argv[1]) == 0) {
                return tt_run_case(&cases[i]);
            }
        }
        fprintf(stderr, "%s: unknown test case \"%s\" (not listed in main?)\n", suite, argv[1]);
        return 2;
    }
    for (i = 0; i < n; i++) {
        failed += tt_run_case(&cases[i]);
    }
    printf("%s: %d of %d cases failed\n", suite, failed, (int)n);
    return failed != 0;
}

#endif /* TOI_TEST_H */
