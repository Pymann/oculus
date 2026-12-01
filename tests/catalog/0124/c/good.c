int sum8(const int values[8]);

int call(void)
{
    int full[8] = { 0 };
    int bigger[12] = { 0 };
    return sum8(full) + sum8(bigger);
}
