#include <string.h>

void elem_shift_row(int grid[2][4])
{
    (void)memcpy(&grid[0][0], &grid[0][2], 4U * sizeof(int));
}
