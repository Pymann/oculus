#include <threads.h>

static int halves[2];

int elem_split(int value)
{
    mtx_t parts[2];
    if (mtx_init(&parts[0], mtx_plain) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&parts[0]);
    (void)mtx_lock(&parts[1]);
    halves[0] = value / 2;
    halves[1] = value - value / 2;
    (void)mtx_unlock(&parts[1]);
    (void)mtx_unlock(&parts[0]);
    mtx_destroy(&parts[0]);
    return 0;
}
