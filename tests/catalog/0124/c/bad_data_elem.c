int sum8(const int values[8]);

int elem_row_total(void)
{
    int grid[3][4] = { { 0 } };
    return sum8(grid[1]);
}
