#include <stdlib.h>

struct table {
    int *cells;
    size_t count;
};

void owner_setup(struct table *table, size_t count)
{
    int *cells = calloc(count, sizeof *cells);
    table->cells = cells;
    table->count = (cells != NULL) ? count : 0U;
}
