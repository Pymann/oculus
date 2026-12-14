#include <pthread.h>

static pthread_mutex_t counter_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t counter_changed = PTHREAD_COND_INITIALIZER;
static int counter;

void pthread_bump(void)
{
    (void)pthread_mutex_lock(&counter_lock);
    counter++;
    (void)pthread_cond_signal(&counter_changed);
    (void)pthread_mutex_unlock(&counter_lock);
}
