#include <threads.h>
#include <time.h>

static mtx_t checked_lock;
static int checked_value;

int checked_set(int value)
{
    struct timespec until;
    (void)timespec_get(&until, TIME_UTC);
    until.tv_sec += 1;
    if (mtx_timedlock(&checked_lock, &until) != thrd_success) {
        return -1;   /* not acquired: nothing to unlock */
    }
    checked_value = value;
    (void)mtx_unlock(&checked_lock);
    return 0;
}
