#include <threads.h>

static mtx_t elem_lock;
static cnd_t elem_wake;
static int elem_mailbox[8];

int elem_receive(int box)
{
    int message;
    (void)mtx_lock(&elem_lock);
    while (elem_mailbox[box] == 0) {
        (void)cnd_wait(&elem_wake, &elem_lock);
    }
    message = elem_mailbox[box];
    elem_mailbox[box] = 0;
    (void)mtx_unlock(&elem_lock);
    return message;
}

void elem_send(int box, int message)
{
    (void)mtx_lock(&elem_lock);
    elem_mailbox[box] = message;
    (void)cnd_signal(&elem_wake);   /* may wake the owner of another box */
    (void)mtx_unlock(&elem_lock);
}
