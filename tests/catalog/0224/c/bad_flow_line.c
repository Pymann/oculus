#include <threads.h>

static mtx_t line_lock;
static int line_value;

void line_reset(void)
{
    (void)mtx_lock(&line_lock);
    line_value = 0;
    (void)mtx_lock(&line_lock);
    line_value = 1;
    (void)mtx_unlock(&line_lock);
}
