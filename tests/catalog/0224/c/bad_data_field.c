#include <threads.h>

struct field_account {
    mtx_t lock;
    long balance;
};

int field_init(struct field_account *account)
{
    account->balance = 0;
    return mtx_init(&account->lock, mtx_plain);
}

void field_transfer(struct field_account *account, long amount)
{
    (void)mtx_lock(&account->lock);
    account->balance -= amount;
    (void)mtx_lock(&account->lock);
    account->balance += amount;
    (void)mtx_unlock(&account->lock);
}
