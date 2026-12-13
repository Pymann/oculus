int loop_largest(const int *values, int count)
{
    const int *best = &values[0];
    for (int index = 1; index < count; index++) {
        int candidate = values[index];
        if (candidate > *best) {
            best = &candidate;
        }
    }
    return *best;
}
