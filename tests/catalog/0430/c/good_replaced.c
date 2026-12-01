#include <stdio.h>
#include <stdlib.h>

void report(int count)
{
    const char *pattern = getenv("REPORT_FORMAT");
    if (pattern == NULL) {
        pattern = "%d\n";
    }
    (void)printf("%s", pattern);
    (void)printf("%d\n", count);
}
