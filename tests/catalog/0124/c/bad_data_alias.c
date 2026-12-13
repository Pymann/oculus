int sum8(const int values[8]);

int alias_total(void)
{
    int small[4] = { 1, 2, 3, 4 };
    const int *view = small;
    return sum8(view);
}
