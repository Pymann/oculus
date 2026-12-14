unsigned long long param_double_bits(double value)
{
    return *(unsigned long long *)&value;
}
