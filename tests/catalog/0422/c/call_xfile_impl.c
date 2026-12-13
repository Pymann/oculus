#include <stddef.h>

static int xfile_slots[8];

/* returns NULL for keys outside the table */
int *xfile_lookup(int key)
{
    if ((key < 0) || (key >= 8)) {
        return NULL;
    }
    return &xfile_slots[key];
}
