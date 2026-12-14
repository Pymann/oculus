#include <stdlib.h>
#include <string.h>

static char switch_fallback[32];

void switch_fill(int mode, size_t size)
{
    char *target;
    switch (mode) {
    case 0:
        target = switch_fallback;
        size = sizeof switch_fallback;
        break;
    default:
        target = malloc(size);
        break;
    }
    if (target != NULL) {
        (void)memset(target, ' ', size);
    }
    free(target);
}
