#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int value;

void update(int locked, int handle)
{
    if (locked != 0) {
        (void)pthread_mutex_lock(&lock);
    }
    (void)write(handle, &value, sizeof value);   /* not locked on every path */
    if (locked != 0) {
        (void)pthread_mutex_unlock(&lock);
    }
}
