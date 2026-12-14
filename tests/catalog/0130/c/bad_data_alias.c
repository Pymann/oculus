int alias_read(void)
{
    int values[4] = { 1, 2, 3, 4 };
    int *cursor = values + 2;
    return cursor[2];   /* values[4] */
}
