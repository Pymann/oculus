#include <threads.h>

static mtx_t loop_lock;
static int loop_total;

void loop_add(const int *values, int count)
{
    int index;
    (void)mtx_lock(&loop_lock);
    for (index = 0; index < count; ++index) {
        loop_total += values[index];
        (void)mtx_unlock(&loop_lock);
    }
}
