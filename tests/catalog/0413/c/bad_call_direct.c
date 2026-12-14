#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>

static int direct_progress;

static void *direct_work(void *argument)
{
    int step;
    (void)argument;
    for (step = 1; step <= 100; ++step) {
        direct_progress = step;
    }
    return NULL;
}

void direct_run(void)
{
    pthread_t worker;
    if (pthread_create(&worker, NULL, direct_work, NULL) != 0) {
        return;
    }
    printf("%d\n", direct_progress);   /* read while the worker writes */
    (void)pthread_join(worker, NULL);
}
