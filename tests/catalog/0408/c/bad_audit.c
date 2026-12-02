#include <threads.h>

extern mtx_t accounts;
extern mtx_t journal;
extern mtx_t stock;
extern mtx_t orders;

void audit(void)
{
    (void)mtx_lock(&journal);
    (void)mtx_lock(&accounts);
    (void)mtx_unlock(&accounts);
    (void)mtx_unlock(&journal);
}

void reorder(void)
{
    (void)mtx_lock(&orders);
    (void)mtx_lock(&stock);
    (void)mtx_unlock(&stock);
    (void)mtx_unlock(&orders);
}
