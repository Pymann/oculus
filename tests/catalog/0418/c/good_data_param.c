[[unsequenced]] void param_split(int value, int *high, int *low)
{
    *high = value / 100;
    *low = value % 100;
}
