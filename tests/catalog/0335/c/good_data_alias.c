int alias_outer(int outer)
{
    int *pointer;
    {
        int unused = outer;
        (void)unused;
        pointer = &outer;     /* set inside the block, but to an outer object */
    }
    return *pointer;
}
