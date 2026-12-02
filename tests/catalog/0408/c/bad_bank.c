#include <threads.h>

mtx_t accounts;
mtx_t journal;
mtx_t stock;
mtx_t orders;

static void note(void)
{
    (void)mtx_lock(&journal);
    (void)mtx_unlock(&journal);
}

void book(void)
{
    (void)mtx_lock(&accounts);
    note();   /* locks journal while accounts is held */
    (void)mtx_unlock(&accounts);
}

void restock(void)
{
    (void)mtx_lock(&stock);
    (void)mtx_lock(&orders);
    (void)mtx_unlock(&orders);
    (void)mtx_unlock(&stock);
}
