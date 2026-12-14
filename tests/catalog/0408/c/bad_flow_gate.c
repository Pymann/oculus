#include <threads.h>

static mtx_t gate_admin;
static mtx_t gate_disk;
static mtx_t gate_net;

void gate_maintain(void)
{
    (void)mtx_lock(&gate_admin);   /* only this path takes the gate */
    (void)mtx_lock(&gate_disk);
    (void)mtx_lock(&gate_net);
    (void)mtx_unlock(&gate_net);
    (void)mtx_unlock(&gate_disk);
    (void)mtx_unlock(&gate_admin);
}

void gate_sync(void)
{
    (void)mtx_lock(&gate_net);
    (void)mtx_lock(&gate_disk);
    (void)mtx_unlock(&gate_disk);
    (void)mtx_unlock(&gate_net);
}
