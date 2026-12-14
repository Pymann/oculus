#include <threads.h>

static mtx_t line_lock;
static int line_value;

int line_read(void)
{
    int copy;
    (void)mtx_lock(&line_lock);
    copy = line_value;
    return copy;
}
