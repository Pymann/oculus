#include <threads.h>

extern mtx_t ledger;
extern mtx_t accounts;
extern mtx_t journal;

void audit(void)
{
    (void)mtx_lock(&ledger);    /* both orders run under ledger only */
    (void)mtx_lock(&journal);
    (void)mtx_lock(&accounts);
    (void)mtx_unlock(&accounts);
    (void)mtx_unlock(&journal);
    (void)mtx_unlock(&ledger);
}

int peek(void)
{
    int seen = 0;
    (void)mtx_lock(&journal);
    if (mtx_trylock(&accounts) == thrd_success) {   /* does not wait */
        seen = 1;
        (void)mtx_unlock(&accounts);
    }
    (void)mtx_unlock(&journal);
    return seen;
}
