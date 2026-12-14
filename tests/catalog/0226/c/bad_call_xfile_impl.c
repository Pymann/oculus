#include <threads.h>

tss_t xfile_key;

void *xfile_recall(void)
{
    return tss_get(xfile_key);
}
