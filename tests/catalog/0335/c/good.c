int read_later(void)
{
    int value = 4;
    int *pointer = &value;
    {
        value = 5;
    }
    return *pointer;
}
