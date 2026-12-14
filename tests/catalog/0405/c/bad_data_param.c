#include <threads.h>

struct param_job { unsigned int started : 1; unsigned int cancelled : 1; };

static int param_runner(void *argument)
{
    struct param_job *job = argument;
    job->started = 1U;
    return 0;
}

static int param_canceller(void *argument)
{
    struct param_job *job = argument;
    job->cancelled = 1U;
    return 0;
}

void param_run(void)
{
    static struct param_job job;
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, param_runner, &job);
    (void)thrd_create(&b, param_canceller, &job);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
