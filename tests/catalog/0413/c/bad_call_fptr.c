#include <threads.h>

static int fptr_mode;

static void fptr_switch_mode(void)
{
    fptr_mode = 2;
}

static void (*fptr_handler)(void) = fptr_switch_mode;

static int fptr_work(void *argument)
{
    (void)argument;
    fptr_handler();
    return 0;
}

void fptr_run(void)
{
    thrd_t worker;
    (void)thrd_create(&worker, fptr_work, NULL);
    fptr_mode = 1;
    (void)thrd_join(worker, NULL);
}
