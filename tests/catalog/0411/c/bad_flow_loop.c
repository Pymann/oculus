#include <threads.h>

static mtx_t loop_lock;
static cnd_t loop_tick;
static unsigned long loop_now;

void loop_sleep_until(unsigned long deadline)
{
    (void)mtx_lock(&loop_lock);
    while (loop_now < deadline) {   /* every sleeper has its own deadline */
        (void)cnd_wait(&loop_tick, &loop_lock);
    }
    (void)mtx_unlock(&loop_lock);
}

void loop_advance(unsigned long steps)
{
    unsigned long i;
    for (i = 0; i < steps; i++) {
        (void)mtx_lock(&loop_lock);
        loop_now++;
        (void)cnd_signal(&loop_tick);
        (void)mtx_unlock(&loop_lock);
    }
}
