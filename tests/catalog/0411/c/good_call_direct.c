#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

static pthread_mutex_t gdirect_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t gdirect_moved = PTHREAD_COND_INITIALIZER;
static int gdirect_floor;

void gdirect_wait_floor(int wanted)
{
    (void)pthread_mutex_lock(&gdirect_lock);
    while (gdirect_floor != wanted) {
        (void)pthread_cond_wait(&gdirect_moved, &gdirect_lock);
    }
    (void)pthread_mutex_unlock(&gdirect_lock);
}

void gdirect_arrive(int floor)
{
    (void)pthread_mutex_lock(&gdirect_lock);
    gdirect_floor = floor;
    (void)pthread_cond_broadcast(&gdirect_moved);   /* every waiter rechecks */
    (void)pthread_mutex_unlock(&gdirect_lock);
}
