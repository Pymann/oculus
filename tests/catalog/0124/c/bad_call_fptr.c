int sum8(const int values[8]);

int fptr_total(void)
{
    int (*reduce)(const int values[8]) = sum8;
    int small[2] = { 7, 8 };
    return reduce(small);
}
