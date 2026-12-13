#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

static pthread_mutex_t direct_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t direct_moved = PTHREAD_COND_INITIALIZER;
static int direct_floor;

void direct_wait_floor(int wanted)
{
    (void)pthread_mutex_lock(&direct_lock);
    while (direct_floor != wanted) {
        (void)pthread_cond_wait(&direct_moved, &direct_lock);
    }
    (void)pthread_mutex_unlock(&direct_lock);
}

void direct_arrive(int floor)
{
    (void)pthread_mutex_lock(&direct_lock);
    direct_floor = floor;
    (void)pthread_cond_signal(&direct_moved);
    (void)pthread_mutex_unlock(&direct_lock);
}
