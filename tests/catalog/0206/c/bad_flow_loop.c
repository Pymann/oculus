#include <stdio.h>
#include <string.h>

void loop_pairs(void)
{
    const char *previous = strerror(1);
    for (int code = 2; code < 5; ++code) {
        const char *current = strerror(code);
        (void)printf("%s / %s\n", previous, current);
        previous = current;
    }
}
