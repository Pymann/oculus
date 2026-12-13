#include <stdio.h>
#include <threads.h>

static mtx_t lock;
static int produced;

static int work_quiet(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    produced++;
    (void)mtx_unlock(&lock);
    return 0;
}

static int work_verbose(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    produced++;
    (void)printf("produced %d\n", produced);
    (void)mtx_unlock(&lock);
    return 0;
}

int fptr_run(int verbose)
{
    thrd_start_t entry = verbose != 0 ? work_verbose : work_quiet;
    thrd_t worker;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, entry, NULL) == thrd_success) {
        mtx_destroy(&lock);
        (void)thrd_join(worker, NULL);
        return 0;
    }
    mtx_destroy(&lock);
    return -1;
}
