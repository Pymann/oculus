#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <time.h>

static pthread_mutex_t switch_lock = PTHREAD_MUTEX_INITIALIZER;
static int switch_state;

void switch_step(int command)
{
    struct timespec pause = { 0, 50000000L };
    (void)pthread_mutex_lock(&switch_lock);
    switch (command) {
    case 0:
        switch_state = 0;
        break;
    case 1:
        (void)nanosleep(&pause, NULL);
        switch_state = 1;
        break;
    default:
        break;
    }
    (void)pthread_mutex_unlock(&switch_lock);
}
