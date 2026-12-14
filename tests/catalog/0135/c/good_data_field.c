#include <stdlib.h>

struct field_slot {
    int *value;
};

int field_attach(struct field_slot *slot, int initial)
{
    int *value = malloc(sizeof *value);
    if (value == NULL) {
        return -1;
    }
    *value = initial;
    slot->value = value;     /* allocated, not automatic */
    return 0;
}
