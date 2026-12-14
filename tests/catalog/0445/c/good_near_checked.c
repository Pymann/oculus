int checked_mean(const int *values, int count)
{
    int sum = 0;
    int index;
    if (count == 0) {
        return 0;
    }
    for (index = 0; index < count; ++index) {
        sum += values[index];
    }
    return sum / count;
}
