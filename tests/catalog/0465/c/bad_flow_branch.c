#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t branch_lock = PTHREAD_MUTEX_INITIALIZER;
static char branch_cache[256];
static ssize_t branch_length;

ssize_t branch_load(int handle, int reload)
{
    ssize_t result;
    (void)pthread_mutex_lock(&branch_lock);
    if (reload) {
        branch_length = read(handle, branch_cache, sizeof branch_cache);
    }
    result = branch_length;
    (void)pthread_mutex_unlock(&branch_lock);
    return result;
}
