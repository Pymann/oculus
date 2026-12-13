#include <stdio.h>
#include <stdlib.h>

void branch_print_count(int count, int custom)
{
    const char *pattern = "%d items\n";
    if (custom != 0) {
        pattern = getenv("COUNT_FORMAT");
    }
    if (pattern != NULL) {
        (void)printf(pattern, count);
    }
}
