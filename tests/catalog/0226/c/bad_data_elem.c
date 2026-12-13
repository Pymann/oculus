#include <threads.h>

static tss_t elem_keys[2];

int elem_start(void *input, void *output)
{
    if (tss_create(&elem_keys[0], NULL) != thrd_success) {
        return -1;
    }
    (void)tss_set(elem_keys[0], input);
    return tss_set(elem_keys[1], output);   /* only elem_keys[0] was created */
}
