#include <threads.h>

static mtx_t fptr_input;
static mtx_t fptr_output;
static int (*const fptr_acquire)(mtx_t *) = mtx_lock;

void fptr_copy(void)
{
    (void)fptr_acquire(&fptr_input);
    (void)fptr_acquire(&fptr_output);
    (void)mtx_unlock(&fptr_output);
    (void)mtx_unlock(&fptr_input);
}

void fptr_echo(void)
{
    (void)fptr_acquire(&fptr_output);
    (void)fptr_acquire(&fptr_input);
    (void)mtx_unlock(&fptr_input);
    (void)mtx_unlock(&fptr_output);
}
