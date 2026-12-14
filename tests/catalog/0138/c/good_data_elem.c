#include <string.h>

void elem_copy_row(int grid[2][4])
{
    (void)memcpy(grid[0], grid[1], sizeof grid[1]);
}
