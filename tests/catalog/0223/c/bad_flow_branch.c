#include <threads.h>

static mtx_t branch_lock;
static int branch_value;

void branch_store(int value, int fast)
{
    if (fast) {
        branch_value = value;
    } else {
        (void)mtx_lock(&branch_lock);
        branch_value = value * 2;
    }
    (void)mtx_unlock(&branch_lock);
}
