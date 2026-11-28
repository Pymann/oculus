void print_value(const int *value);

static int *make(int *result)
{
    const int local = 3;
    print_value(&local);   /* used during the call only */
    *result = local;
    return result;
}
