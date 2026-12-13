int static_read_later(int seed)
{
    int *pointer;
    {
        static int value;
        value = seed;
        pointer = &value;
    }
    return *pointer;
}
