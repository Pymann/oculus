#include <threads.h>

static mtx_t loop_queue;
static mtx_t loop_stats;

void loop_count(int rounds)
{
    int i;
    (void)mtx_lock(&loop_queue);
    for (i = 0; i < rounds; i++) {
        (void)mtx_lock(&loop_stats);
        (void)mtx_unlock(&loop_stats);
    }
    (void)mtx_unlock(&loop_queue);
}

void loop_report(void)
{
    (void)mtx_lock(&loop_stats);
    (void)mtx_lock(&loop_queue);
    (void)mtx_unlock(&loop_queue);
    (void)mtx_unlock(&loop_stats);
}
