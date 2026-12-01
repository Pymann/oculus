#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int value;

ssize_t store(int handle)
{
    ssize_t written;
    (void)pthread_mutex_lock(&lock);
    value++;
    written = write(handle, &value, sizeof value);
    (void)pthread_mutex_unlock(&lock);
    return written;
}
