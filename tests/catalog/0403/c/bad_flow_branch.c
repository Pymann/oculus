#include <stdlib.h>
#include <threads.h>

static tss_t branch_key;
static char branch_small[32];

int branch_init(void)
{
    return tss_create(&branch_key, NULL);
}

int branch_reserve(size_t size)
{
    void *area = branch_small;
    if (size > sizeof branch_small) {
        area = malloc(size);   /* owned on this path */
        if (area == NULL) {
            return -1;
        }
    }
    return tss_set(branch_key, area);
}
