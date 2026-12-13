int alias_next(void)
{
    int value = 3;
    int *first = &value;
    int *second = first;
    return *(second + 1);
}
