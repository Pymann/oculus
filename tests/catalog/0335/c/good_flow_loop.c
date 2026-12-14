int loop_total(const int *values, int count)
{
    int total = 0;
    for (int index = 0; index < count; index++) {
        int squared = values[index] * values[index];
        const int *pointer = &squared;
        total += *pointer;
    }
    return total;
}
