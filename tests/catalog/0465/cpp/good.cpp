#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t plain_lock = PTHREAD_MUTEX_INITIALIZER;
static int plain_value;

ssize_t plain_store(int handle)
{
    (void)pthread_mutex_lock(&plain_lock);
    int copy = ++plain_value;
    (void)pthread_mutex_unlock(&plain_lock);
    return ::write(handle, &copy, sizeof copy);
}
