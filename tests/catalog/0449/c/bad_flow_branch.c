#include <stdlib.h>

double *branch_cell(int wide)
{
    size_t size;
    if (wide) {
        size = sizeof(double);
    } else {
        size = sizeof(float);
    }
    double *cell = malloc(size);
    if (cell != NULL) {
        *cell = 0.0;
    }
    return cell;
}
