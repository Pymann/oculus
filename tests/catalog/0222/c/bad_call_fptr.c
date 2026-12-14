#include <threads.h>

static mtx_t fptr_lock;
static int fptr_jobs;

static int fptr_worker(void *argument)
{
    (void)argument;
    (void)mtx_lock(&fptr_lock);
    fptr_jobs++;
    return 0;
}

int fptr_start(thrd_t *thread)
{
    return thrd_create(thread, fptr_worker, NULL);
}
