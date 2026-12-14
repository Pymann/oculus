template <typename T>
T tmpl_half(T value)
{
    T divisor = 2;
    return value / divisor;
}

int tmpl_use(int input)
{
    return tmpl_half(input);
}
