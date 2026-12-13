int elem_row(void)
{
    int grid[3][4] = { { 0 } };
    const int *row = &grid[1][0];
    return *(row + 3);
}
