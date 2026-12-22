#pragma once

#include <stdio.h>
#include <string.h>

/* Minimal test helpers: count failures, report them, return them from main(). */
static int g_checks;
static int g_failures;

#define CHECK(condition)                                                       \
    do {                                                                       \
        g_checks++;                                                            \
        if (!(condition)) {                                                    \
            g_failures++;                                                      \
            printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #condition);      \
        }                                                                      \
    } while (0)

static int finish(void)
{
    printf("%d Prüfungen, %d Fehler\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
