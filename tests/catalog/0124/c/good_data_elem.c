int sum8(const int values[8]);

int elem_row_sum(void)
{
    int grid[4][8] = { { 0 } };
    return sum8(grid[2]);
}
