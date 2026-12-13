#include <threads.h>

extern tss_t xfile_key;   /* defined in the other file, created nowhere */

int xfile_remember(void *value)
{
    return tss_set(xfile_key, value);
}
