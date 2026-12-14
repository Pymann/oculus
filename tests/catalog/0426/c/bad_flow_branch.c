long long branch_bits(double value, int wide)
{
    if (wide) {
        return *(long long *)&value;
    }
    return (long long)value;
}
