#include <threads.h>

static mtx_t log_lock;
static int log_lines;

void fptr_log_line(void)
{
    int (*acquire)(mtx_t *) = mtx_lock;
    (void)acquire(&log_lock);
    log_lines++;
    (void)mtx_unlock(&log_lock);
}
