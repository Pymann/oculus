#include <stdlib.h>

struct table {
    size_t count;
    int *cells;
};

int field_use(size_t count)
{
    struct table grid;
    grid.count = count;
    grid.cells = calloc(count, sizeof *grid.cells);
    if (grid.cells == NULL) {
        return -1;
    }
    grid.cells[0] = 1;
    free(grid.cells);
    return 0;
}
