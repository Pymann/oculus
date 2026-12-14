#include <threads.h>

int param_pop(mtx_t *guard, int *stack, int *depth)
{
    (void)mtx_lock(guard);
    if (*depth == 0) {
        return -1;
    }
    --*depth;
    (void)mtx_unlock(guard);
    return stack[*depth];
}
