#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sys/types.h>

static pthread_mutex_t xfile_lock = PTHREAD_MUTEX_INITIALIZER;
static int xfile_children;
int xfile_reap(pid_t child);

int xfile_finish(pid_t child)
{
    int status;
    (void)pthread_mutex_lock(&xfile_lock);
    status = xfile_reap(child);
    xfile_children--;
    (void)pthread_mutex_unlock(&xfile_lock);
    return status;
}
