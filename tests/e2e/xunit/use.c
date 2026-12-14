/* Calls into tests/e2e/xunit/store.c. */
#include <stdlib.h>

int *slot_at(int key);
void slot_drop(int *slot);
int *slot_first(void);

void null_from_other_unit(int key)
{
    int *slot = slot_at(key);
    *slot = 1;
}

int released_by_other_unit(void)
{
    int *cell = malloc(sizeof *cell);
    if (cell == NULL) {
        return 0;
    }
    *cell = 4;
    slot_drop(cell);
    return *cell;
}

/* clean from here on */

void tested_first(int key)
{
    int *slot = slot_at(key);
    if (slot != NULL) {
        *slot = 1;
    }
}

void never_null(void)
{
    int *slot = slot_first();
    *slot = 2;
}

unsigned xunit_word_bits(void);

/* the amount is the width the other file returns */
unsigned xunit_top_bit(void) {
    return 1U << xunit_word_bits();
}
