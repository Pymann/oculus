#define _POSIX_C_SOURCE 200809L
#include <pthread.h>

static pthread_mutex_t direct_sessions = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t direct_timers = PTHREAD_MUTEX_INITIALIZER;

void direct_expire(void)
{
    (void)pthread_mutex_lock(&direct_sessions);
    (void)pthread_mutex_lock(&direct_timers);
    (void)pthread_mutex_unlock(&direct_timers);
    (void)pthread_mutex_unlock(&direct_sessions);
}

void direct_tick(void)
{
    (void)pthread_mutex_lock(&direct_timers);
    (void)pthread_mutex_lock(&direct_sessions);
    (void)pthread_mutex_unlock(&direct_sessions);
    (void)pthread_mutex_unlock(&direct_timers);
}
