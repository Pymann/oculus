#include <threads.h>

static mtx_t branch_lock;
static int branch_value;

void branch_store(int value, int checked)
{
    if (checked) {
        (void)mtx_lock(&branch_lock);
        if (value < 0) {
            value = 0;
        }
    }
    (void)mtx_lock(&branch_lock);
    branch_value = value;
    (void)mtx_unlock(&branch_lock);
}
