int loop_sum(void)
{
    int total = 4;
    const int *values = &total;
    int sum = 0;
    int index;
    for (index = 0; index < 4; index++) {
        sum += values[index];
    }
    return sum;
}
