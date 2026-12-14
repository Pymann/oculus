#define _XOPEN_SOURCE 700
#include <pthread.h>

static void *pthread_work(void *argument)
{
    return (void *)(long)*(const int *)argument;
}

void pthread_start(void)
{
    int value = 5;
    pthread_t worker;
    if (pthread_create(&worker, NULL, pthread_work, &value) == 0) {
        (void)pthread_detach(worker);
    }
}
