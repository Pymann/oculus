int corr_scaled(int enabled, int input)
{
    int factor;
    if (enabled) {
        factor = input * 3;
    }
    if (enabled) {
        return factor;
    }
    return 0;
}
