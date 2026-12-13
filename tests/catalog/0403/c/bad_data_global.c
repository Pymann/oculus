#include <stdlib.h>
#include <threads.h>

tss_t global_errbuf_key;

int global_init(void)
{
    return tss_create(&global_errbuf_key, NULL);
}

int global_attach(void)
{
    return tss_set(global_errbuf_key, realloc(NULL, 80U));
}
