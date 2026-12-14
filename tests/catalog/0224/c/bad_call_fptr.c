#include <threads.h>

static mtx_t fptr_lock;
static int fptr_events;

static void fptr_record(void)
{
    (void)mtx_lock(&fptr_lock);
    fptr_events++;
    (void)mtx_unlock(&fptr_lock);
}

static void (*fptr_hook)(void) = fptr_record;

void fptr_notify(void)
{
    (void)mtx_lock(&fptr_lock);
    fptr_hook();
    (void)mtx_unlock(&fptr_lock);
}
