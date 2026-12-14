int array_next(void)
{
    int values[4] = { 1, 2, 3, 4 };
    int *cursor = &values[1];
    return cursor[1] + *(cursor + 2);
}
