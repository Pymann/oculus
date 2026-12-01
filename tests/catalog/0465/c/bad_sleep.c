#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int ready;

void wait_ready(void)
{
    (void)pthread_mutex_lock(&lock);
    while (ready == 0) {
        (void)sleep(1);
    }
    (void)pthread_mutex_unlock(&lock);
}
