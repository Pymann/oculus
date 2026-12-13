static long global_offset = -1L;

unsigned long global_position(void)
{
    return (unsigned long)global_offset;
}
