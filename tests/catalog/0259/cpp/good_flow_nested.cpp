int nested_sum_rows(const int *const *rows, int width, int height)
{
    int sum = 0;
    int row = 0;
    while (row < height) {
        for (int column = 0; column < width; column++) {
            if (rows[row][column] < 0) {
                continue;
            }
            sum += rows[row][column];
        }
        row++;
    }
    return sum;
}
