#include <stddef.h>

static int unset(void)
{
    void *_Atomic handle = NULL;
    return handle == NULL;
}
