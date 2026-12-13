#include <threads.h>

static mtx_t branch_lock;
static int branch_value;

int branch_store(int value)
{
    (void)mtx_lock(&branch_lock);
    if (value >= 0) {
        branch_value = value;
        (void)mtx_unlock(&branch_lock);
    } else {
        branch_value = 0;
    }
    return branch_value;
}
