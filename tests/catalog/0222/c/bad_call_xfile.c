#include <threads.h>

extern mtx_t xfile_lock;
int xfile_valid(int value);

int xfile_set(int *target, int value)
{
    (void)mtx_lock(&xfile_lock);
    if (!xfile_valid(value)) {
        return -1;
    }
    *target = value;
    (void)mtx_unlock(&xfile_lock);
    return 0;
}
