int zero_offset(void)
{
    int value = 5;
    int *cursor = &value;
    return cursor[0] + *(cursor + 0);
}
