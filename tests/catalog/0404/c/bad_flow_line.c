#include <threads.h>

int line_teardown(void)
{
    mtx_t nested;
    if (mtx_init(&nested, mtx_plain | mtx_recursive) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&nested);
    (void)mtx_lock(&nested);
    (void)mtx_unlock(&nested);   /* still held once */
    mtx_destroy(&nested);
    return 0;
}
