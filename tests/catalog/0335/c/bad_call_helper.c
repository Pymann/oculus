static void point_to(int **slot, int *target)
{
    *slot = target;
}

int helper_read_later(int seed)
{
    int *pointer;
    {
        int value = seed + 7;
        point_to(&pointer, &value);
    }
    return *pointer;
}
