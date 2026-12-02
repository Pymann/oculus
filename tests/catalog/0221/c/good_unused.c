#include <threads.h>

static mtx_t spare;
static int counter;

static int work(void *argument)
{
    (void)argument;
    counter++;
    return 0;
}

void run(void)
{
    thrd_t worker;
    (void)mtx_init(&spare, mtx_plain);
    if (thrd_create(&worker, work, NULL) == thrd_success) {
        mtx_destroy(&spare);   /* the thread does not use it */
        (void)thrd_join(worker, NULL);
    }
}
