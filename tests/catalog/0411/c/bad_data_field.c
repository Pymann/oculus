#include <threads.h>

static struct {
    mtx_t lock;
    cnd_t changed;
    int readers;
    int writer;
} field_rw;

void field_read_lock(void)
{
    (void)mtx_lock(&field_rw.lock);
    while (field_rw.writer != 0) {
        (void)cnd_wait(&field_rw.changed, &field_rw.lock);
    }
    field_rw.readers++;
    (void)mtx_unlock(&field_rw.lock);
}

void field_write_lock(void)
{
    (void)mtx_lock(&field_rw.lock);
    while (field_rw.writer != 0 || field_rw.readers != 0) {
        (void)cnd_wait(&field_rw.changed, &field_rw.lock);
    }
    field_rw.writer = 1;
    (void)mtx_unlock(&field_rw.lock);
}

void field_write_unlock(void)
{
    (void)mtx_lock(&field_rw.lock);
    field_rw.writer = 0;
    (void)cnd_signal(&field_rw.changed);   /* wakes one reader or one writer */
    (void)mtx_unlock(&field_rw.lock);
}
