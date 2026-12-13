static int helper_good_next(const int *item)
{
    return *(item + 1);
}

int helper_good_caller(void)
{
    int pair[2] = { 9, 10 };
    return helper_good_next(&pair[0]);
}
