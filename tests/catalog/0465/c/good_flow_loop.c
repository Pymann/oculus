#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t loop_lock = PTHREAD_MUTEX_INITIALIZER;
static int loop_ready;

void loop_wait_ready(void)
{
    for (;;) {
        int ready;
        (void)pthread_mutex_lock(&loop_lock);
        ready = loop_ready;
        (void)pthread_mutex_unlock(&loop_lock);
        if (ready != 0) {
            break;
        }
        (void)sleep(1);
    }
}
