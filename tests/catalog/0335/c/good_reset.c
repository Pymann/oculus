int read_reset(int fallback)
{
    int *pointer = &fallback;
    {
        int value = 4;
        pointer = &value;
        fallback += *pointer;
    }
    pointer = &fallback;
    return *pointer;
}
