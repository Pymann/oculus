int branch_scaled(int wide)
{
    double scale = 1.0;
    if (wide != 0) {
        scale = 1e12;
    }
    return (int)scale;
}
