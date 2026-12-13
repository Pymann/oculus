#include <threads.h>

static mtx_t branch_lock;
static int branch_hits;

static int branch_work(void *argument)
{
    int fast = argument != NULL;
    if (fast) {
        branch_hits++;
    } else {
        (void)mtx_lock(&branch_lock);
        branch_hits++;
        (void)mtx_unlock(&branch_lock);
    }
    return 0;
}

void branch_run(void)
{
    static int marker;
    thrd_t first;
    thrd_t second;
    (void)mtx_init(&branch_lock, mtx_plain);
    (void)thrd_create(&first, branch_work, &marker);
    (void)thrd_create(&second, branch_work, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
