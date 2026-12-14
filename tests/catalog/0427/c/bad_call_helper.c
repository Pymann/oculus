static const int helper_level = 1;

static void helper_store(const int *target, int value)
{
    int *writable = (int *)target;
    *writable = value;
}

void helper_raise_level(void)
{
    helper_store(&helper_level, 2);
}
