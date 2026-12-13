int loop_mean(const int *values, int count)
{
    int sum = 0;
    int index;
    for (index = 0; index < count; ++index) {
        sum += values[index];
    }
    return sum / count;
}
