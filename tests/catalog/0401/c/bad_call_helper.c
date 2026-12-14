static int helper_next(const int *item)
{
    return *(item + 1);
}

int helper_caller(void)
{
    int single = 9;
    return helper_next(&single);
}
