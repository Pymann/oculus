#include <stdlib.h>
#include <string.h>

void corr_clear(size_t size, int on_heap)
{
    char local[64];
    char *target = local;
    if (on_heap) {
        target = malloc(size);
        if (target == NULL) {
            return;
        }
    } else {
        size = sizeof local;
    }
    (void)memset(target, 0, size);
    if (on_heap) {
        free(target);
    }
}
