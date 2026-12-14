#include <stdlib.h>

void *branch_new_cell(int wide)
{
    void *cell;
    if (wide) {
        double *wide_cell = malloc(sizeof *wide_cell);
        cell = wide_cell;
    } else {
        float *narrow_cell = malloc(sizeof *narrow_cell);
        cell = narrow_cell;
    }
    return cell;
}
