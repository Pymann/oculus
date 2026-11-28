static long settings(void)
{
    const long limit = 100L;
    const unsigned long mask = 0xFFUL;
    return limit + (long)mask;
}
