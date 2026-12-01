#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static int value;

ssize_t store(int handle)
{
    int copy;
    (void)pthread_mutex_lock(&lock);
    while (value == 0) {
        (void)pthread_cond_wait(&changed, &lock);
    }
    copy = value;
    (void)pthread_mutex_unlock(&lock);
    return write(handle, &copy, sizeof copy);
}
