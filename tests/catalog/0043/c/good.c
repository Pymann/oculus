static unsigned int settings(void)
{
    const unsigned int high_bit = 0x80000000U;
    const int small = 0x7F;
    return high_bit | (unsigned int)small;
}
