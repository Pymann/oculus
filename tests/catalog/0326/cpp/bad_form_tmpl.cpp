template <typename T>
T tmpl_clamp(T value, T high)
{
    T result;
    result = value;
    result = (value > high) ? high : value;
    return result;
}

int tmpl_use(int input)
{
    return tmpl_clamp(input, 10);
}
