/* OC-0126: printf, fprintf to the console and the copy functions return
 * what nobody needs; their results may be dropped.  A dropped result of an
 * own function, or of fprintf to a file, is reported. */
#include <stdio.h>
#include <string.h>

static int checked_step(int value) {
    return value + 1;
}

void report_value(FILE *out, int value) {
    char buffer[32];
    int copy = 0;
    fprintf(stderr, "value %d\n", value);
    snprintf(buffer, sizeof buffer, "%d", value);
    memcpy(&copy, &value, sizeof copy);
    memset(buffer, 0, sizeof buffer);
    checked_step(copy);
    fprintf(out, "value %d\n", value);
}
