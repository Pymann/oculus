#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

static void *work(void *argument)
{
    int previous = 0;
    (void)pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, &previous);
    pthread_testcancel();
    return argument;
}
