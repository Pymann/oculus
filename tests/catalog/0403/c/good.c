#include <stdlib.h>
#include <threads.h>

static tss_t buffer_key;

int setup(void)
{
    return tss_create(&buffer_key, free);
}

void use(void)
{
    (void)tss_set(buffer_key, malloc(64U));
}
