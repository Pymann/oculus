unsigned long onepast_count(void)
{
    int values[4] = { 1, 2, 3, 4 };
    const int *end = values + 4;
    return (unsigned long)(end - values);
}
