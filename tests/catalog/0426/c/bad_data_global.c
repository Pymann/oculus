static double global_scale = 1.5;

long global_scale_bits(void)
{
    return *(long *)&global_scale;
}
