#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t helper_lock = PTHREAD_MUTEX_INITIALIZER;
static int helper_dirty;

static int helper_flush(int handle)
{
    return fsync(handle);
}

int helper_commit(int handle)
{
    int result;
    (void)pthread_mutex_lock(&helper_lock);
    result = helper_flush(handle);
    helper_dirty = 0;
    (void)pthread_mutex_unlock(&helper_lock);
    return result;
}
