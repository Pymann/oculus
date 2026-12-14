#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t helper_lock = PTHREAD_MUTEX_INITIALIZER;
static int helper_value;

static int helper_snapshot(void)
{
    int copy;
    (void)pthread_mutex_lock(&helper_lock);
    copy = helper_value;
    (void)pthread_mutex_unlock(&helper_lock);
    return copy;
}

ssize_t helper_store(int handle)
{
    int copy = helper_snapshot();
    return write(handle, &copy, sizeof copy);
}
