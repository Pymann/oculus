#include <threads.h>

struct param_account {
    mtx_t lock;
    long balance;
};

/* param_move(a, b) in one thread and param_move(b, a) in another deadlock */
void param_move(struct param_account *from, struct param_account *to, long amount)
{
    (void)mtx_lock(&from->lock);
    (void)mtx_lock(&to->lock);
    from->balance -= amount;
    to->balance += amount;
    (void)mtx_unlock(&to->lock);
    (void)mtx_unlock(&from->lock);
}

void param_settle(struct param_account *mine, struct param_account *bank)
{
    param_move(mine, bank, 10);
    param_move(bank, mine, 5);
}
