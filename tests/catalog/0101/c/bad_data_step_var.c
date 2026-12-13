int step_var_sample(const int *items, int count)
{
    int step = 1;
    int sum = 0;
    for (int index = 0; index < count; index += step) {
        sum += items[index];
        step++;
    }
    return sum;
}
