#include <threads.h>

struct field_job {
    int first;
    int last;
};

static int field_work(void *argument)
{
    const struct field_job *job = argument;
    return job->last - job->first;
}

void field_start(void)
{
    struct field_job job = { 1, 10 };
    thrd_t worker;
    if (thrd_create(&worker, field_work, &job) == thrd_success) {
        (void)thrd_detach(worker);
    }
}
