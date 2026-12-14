#include <stdlib.h>

static int *heap_make(void)
{
    const int *view = malloc(sizeof *view);
    if (view == NULL) {
        return NULL;
    }
    int *writable = (int *)view;   /* allocated storage is not defined const */
    *writable = 0;
    return writable;
}
