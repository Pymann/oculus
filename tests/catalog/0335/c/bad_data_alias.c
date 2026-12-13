long alias_read_copy(long seed)
{
    long *pointer;
    long *copy;
    {
        long value = seed * 3;
        pointer = &value;
    }
    copy = pointer;
    return *copy;
}
