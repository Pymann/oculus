#include <threads.h>

static tss_t slot_key;
static int slot_table[8];

int slot_init(void)
{
    return tss_create(&slot_key, NULL);
}

/* the stored pointer refers to a static array element: nothing to free */
int slot_attach(int index)
{
    return tss_set(slot_key, &slot_table[index & 7]);
}
