#include <threads.h>

mtx_t ledger;
mtx_t accounts;
mtx_t journal;

static void note(void)
{
    (void)mtx_lock(&journal);
    (void)mtx_unlock(&journal);
}

void book(void)
{
    (void)mtx_lock(&ledger);
    (void)mtx_lock(&accounts);
    note();
    (void)mtx_unlock(&accounts);
    (void)mtx_unlock(&ledger);
}

void close_day(void)
{
    (void)mtx_lock(&ledger);
    note();
    (void)mtx_lock(&accounts);   /* journal is no longer held */
    (void)mtx_unlock(&accounts);
    (void)mtx_unlock(&ledger);
}
