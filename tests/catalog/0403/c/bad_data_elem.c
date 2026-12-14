#include <stdlib.h>
#include <threads.h>

static tss_t elem_keys[4];

int elem_init(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (tss_create(&elem_keys[i], NULL) != thrd_success) {
            return -1;
        }
    }
    return 0;
}

int elem_attach(int slot)
{
    return tss_set(elem_keys[slot], malloc(32U));
}
