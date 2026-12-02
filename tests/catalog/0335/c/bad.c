int read_later(void)
{
    int *pointer;
    {
        int value = 4;
        pointer = &value;
    }
    return *pointer;
}
