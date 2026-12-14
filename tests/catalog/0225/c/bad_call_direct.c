#include <threads.h>
#include <time.h>

static cnd_t direct_changed;
static mtx_t direct_reader;
static mtx_t direct_writer;
static int direct_count;

void direct_wait_data(void)
{
    (void)mtx_lock(&direct_reader);
    while (direct_count == 0) {
        (void)cnd_wait(&direct_changed, &direct_reader);
    }
    (void)mtx_unlock(&direct_reader);
}

int direct_wait_space(const struct timespec *until)
{
    int status = thrd_success;
    (void)mtx_lock(&direct_writer);
    while (direct_count >= 8 && status == thrd_success) {
        status = cnd_timedwait(&direct_changed, &direct_writer, until);
    }
    (void)mtx_unlock(&direct_writer);
    return status;
}
