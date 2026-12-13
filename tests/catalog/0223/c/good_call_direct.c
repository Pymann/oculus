#include <threads.h>
#include <time.h>

static mtx_t direct_lock;
static cnd_t direct_ready;
static int direct_flag;

int direct_wait_for(long seconds)
{
    struct timespec until;
    int status = thrd_success;
    (void)timespec_get(&until, TIME_UTC);
    until.tv_sec += seconds;
    (void)mtx_lock(&direct_lock);
    while (direct_flag == 0 && status == thrd_success) {
        status = cnd_timedwait(&direct_ready, &direct_lock, &until);
    }
    (void)mtx_unlock(&direct_lock);
    return direct_flag;
}
