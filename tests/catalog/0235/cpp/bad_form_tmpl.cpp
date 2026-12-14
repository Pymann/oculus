template <typename T>
T tmpl_scale(T value)
{
    T factor = 2;
    return value * 2;
}

int tmpl_use(int input)
{
    return tmpl_scale(input);
}
