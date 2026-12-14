/* The other unit of tests/e2e/xunit/use.c: what these functions do is only
   known to a caller through the cross-unit pass of the path engine. */
#include <stddef.h>
#include <stdlib.h>

static int slots[8];

int *slot_at(int key)
{
    if ((key < 0) || (key >= 8)) {
        return NULL;
    }
    return &slots[key];
}

void slot_drop(int *slot)
{
    free(slot);
}

int *slot_first(void)
{
    return &slots[0];
}

/* the width of a word, always the same number */
unsigned xunit_word_bits(void) {
    return 32U;
}
