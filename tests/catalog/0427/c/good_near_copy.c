static const int copy_base = 10;

static int copy_scaled(int factor)
{
    int value = copy_base;
    value *= factor;
    return value;
}
