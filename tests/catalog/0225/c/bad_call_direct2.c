#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

static pthread_cond_t posix_changed = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t posix_first = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t posix_second = PTHREAD_MUTEX_INITIALIZER;
static int posix_state;

void posix_wait_start(void)
{
    (void)pthread_mutex_lock(&posix_first);
    while (posix_state == 0) {
        (void)pthread_cond_wait(&posix_changed, &posix_first);
    }
    (void)pthread_mutex_unlock(&posix_first);
}

void posix_wait_stop(void)
{
    (void)pthread_mutex_lock(&posix_second);
    while (posix_state != 2) {
        (void)pthread_cond_wait(&posix_changed, &posix_second);
    }
    (void)pthread_mutex_unlock(&posix_second);
}
