#include <stdlib.h>
#include <threads.h>

static mtx_t goto_lock;
static int *goto_buffer;

int goto_grow(size_t count)
{
    int *bigger;
    int result = 0;
    (void)mtx_lock(&goto_lock);
    bigger = realloc(goto_buffer, count * sizeof *bigger);
    if (bigger == NULL) {
        result = -1;
        goto out;
    }
    goto_buffer = bigger;
    (void)mtx_unlock(&goto_lock);
out:
    return result;
}
