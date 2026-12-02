int sum(void)
{
    int values[4] = { 1, 2, 3, 4 };
    int total = 0;
    int *end = values + 4;   /* one past the end: may be formed, not dereferenced */
    for (int *item = values; item != end; item++) {
        total += *item;
    }
    return total;
}

int at(const int *values, int count, int index)
{
    if ((index >= 0) && (index < count)) {
        return values[index];
    }
    return 0;
}
