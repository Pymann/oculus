#include <threads.h>

static mtx_t direct_lock;
static cnd_t direct_ready;
static int direct_flag;

void direct_wait(void)
{
    while (direct_flag == 0) {
        (void)cnd_wait(&direct_ready, &direct_lock);
    }
}
