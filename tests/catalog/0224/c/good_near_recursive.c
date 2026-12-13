#include <threads.h>

static mtx_t recursive_lock;
static int recursive_depth;

int recursive_setup(void)
{
    return mtx_init(&recursive_lock, mtx_plain | mtx_recursive);
}

void recursive_enter(int levels)
{
    (void)mtx_lock(&recursive_lock);
    recursive_depth++;
    if (levels > 0) {
        recursive_enter(levels - 1);
    }
    (void)mtx_unlock(&recursive_lock);
}
