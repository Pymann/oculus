#include <stdlib.h>
#include <threads.h>

#define NO_DESTRUCTOR ((tss_dtor_t)0)

static tss_t macro_key;

int macro_init(void)
{
    return tss_create(&macro_key, NO_DESTRUCTOR);
}

int macro_attach(void)
{
    return tss_set(macro_key, aligned_alloc(64U, 256U));
}
