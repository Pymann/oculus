#include <stddef.h>

int void_is_open(void *handle)
{
    return handle != NULL;   /* opaque handle */
}
