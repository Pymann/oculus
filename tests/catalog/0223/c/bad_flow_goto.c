#include <stdlib.h>
#include <threads.h>

static mtx_t goto_lock;
static char *goto_name;

int goto_rename(const char *source, size_t length)
{
    char *copy = malloc(length + 1);
    int result = 0;
    if (copy == NULL) {
        result = -1;
        goto out;
    }
    (void)mtx_lock(&goto_lock);
    for (size_t index = 0; index <= length; ++index) {
        copy[index] = source[index];
    }
    free(goto_name);
    goto_name = copy;
out:
    (void)mtx_unlock(&goto_lock);
    return result;
}
