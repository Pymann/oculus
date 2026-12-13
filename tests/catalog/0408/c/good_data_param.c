#include <threads.h>

struct gparam_account {
    mtx_t lock;
    unsigned int id;   /* unique, fixes the lock order */
    long balance;
};

void gparam_move(struct gparam_account *from, struct gparam_account *to, long amount)
{
    struct gparam_account *first;
    struct gparam_account *second;
    if (from == to) {
        return;
    }
    first = (from->id < to->id) ? from : to;
    second = (from->id < to->id) ? to : from;
    (void)mtx_lock(&first->lock);
    (void)mtx_lock(&second->lock);
    from->balance -= amount;
    to->balance += amount;
    (void)mtx_unlock(&second->lock);
    (void)mtx_unlock(&first->lock);
}
