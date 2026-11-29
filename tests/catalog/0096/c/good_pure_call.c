static int is_even(int value)
{
    return (value % 2) == 0;
}

int count_even(const int *values, int count)
{
    int found = 0;
    int index = 0;
    while (index < count) {
        if (is_even(values[index++]) != 0) {
            found += 1;
        }
    }
    return found;
}
