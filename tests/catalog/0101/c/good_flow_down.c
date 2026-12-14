int down_sum_even(const int *items, int count)
{
    const int step = 2;
    int sum = 0;
    for (int index = count - 1; index >= 0; index -= step) {
        sum += items[index];
    }
    return sum;
}
