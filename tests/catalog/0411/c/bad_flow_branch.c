#include <threads.h>

static mtx_t branch_lock;
static cnd_t branch_event;
static int branch_reads;
static int branch_writes;

void branch_wait_read(void)
{
    (void)mtx_lock(&branch_lock);
    while (branch_reads == 0) {
        (void)cnd_wait(&branch_event, &branch_lock);
    }
    branch_reads--;
    (void)mtx_unlock(&branch_lock);
}

void branch_wait_write(void)
{
    (void)mtx_lock(&branch_lock);
    while (branch_writes == 0) {
        (void)cnd_wait(&branch_event, &branch_lock);
    }
    branch_writes--;
    (void)mtx_unlock(&branch_lock);
}

void branch_ready(int readable)
{
    (void)mtx_lock(&branch_lock);
    if (readable != 0) {
        branch_reads++;
        (void)cnd_signal(&branch_event);
    } else {
        branch_writes++;
        (void)cnd_broadcast(&branch_event);
    }
    (void)mtx_unlock(&branch_lock);
}
