#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t tmpl_lock = PTHREAD_MUTEX_INITIALIZER;

template <typename Record>
ssize_t tmpl_save(int handle, const Record &record)
{
    (void)pthread_mutex_lock(&tmpl_lock);
    ssize_t written = write(handle, &record, sizeof record);
    (void)pthread_mutex_unlock(&tmpl_lock);
    return written;
}

ssize_t tmpl_save_count(int handle, long count)
{
    return tmpl_save(handle, count);
}
