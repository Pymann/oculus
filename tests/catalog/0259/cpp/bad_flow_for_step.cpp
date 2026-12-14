int step_sum_powers(const int *items, int count)
{
    int sum = 0;
    for (int index = 1; index < count; index = index * 2) {
        if (items[index] < 0) {
            continue;
        }
        sum += items[index];
    }
    return sum;
}
