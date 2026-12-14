#include <stdlib.h>
#include <threads.h>

static tss_t label_key;    /* static data only */
static tss_t buffer_key2;  /* allocated data, released by free */
static char label_default[] = "worker";

int otherkey_init(void)
{
    if (tss_create(&label_key, NULL) != thrd_success) {
        return -1;
    }
    return tss_create(&buffer_key2, free);
}

int otherkey_attach(void)
{
    (void)tss_set(label_key, label_default);
    return tss_set(buffer_key2, malloc(64U));
}
