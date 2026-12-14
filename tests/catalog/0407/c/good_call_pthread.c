#define _XOPEN_SOURCE 700
#include <pthread.h>

static void *pthread_good_work(void *argument)
{
    return (void *)(long)*(const int *)argument;
}

void pthread_good_start(void)
{
    int value = 5;
    pthread_t worker;
    if (pthread_create(&worker, NULL, pthread_good_work, &value) == 0) {
        (void)pthread_join(worker, NULL);
    }
}
