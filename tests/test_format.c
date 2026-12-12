#include "adagcore/format.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond)                                                  \
    do {                                                             \
        if (!(cond)) {                                               \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            failures++;                                              \
        }                                                            \
    } while (0)

static void expect(uint64_t seconds, const char *expected)
{
    char buf[64];
    CHECK(format_uptime(seconds, buf, sizeof buf) == 0);
    CHECK(strcmp(buf, expected) == 0);
}

int main(void)
{
    expect(0,      "0d 0h 0m");
    expect(59,     "0d 0h 0m");
    expect(60,     "0d 0h 1m");
    expect(3661,   "0d 1h 1m");
    expect(90061,  "1d 1h 1m");

    char tiny[4];
    CHECK(format_uptime(90061, tiny, sizeof tiny) == 0);
    CHECK(strlen(tiny) == 3);              /* truncated, still terminated */

    CHECK(format_uptime(1, NULL, 10) == -1);
    CHECK(format_uptime(1, tiny, 0) == -1);

    if (failures == 0) {
        printf("All tests passed\n");
    }
    return failures == 0 ? 0 : 1;
}