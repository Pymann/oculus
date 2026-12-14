#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

static pthread_mutex_t direct_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t direct_worker;
static int direct_running;

void direct_stop(void)
{
    (void)pthread_mutex_lock(&direct_lock);
    if (direct_running) {
        (void)pthread_join(direct_worker, NULL);
        direct_running = 0;
    }
    (void)pthread_mutex_unlock(&direct_lock);
}
