template <typename T>
const T &tmpl_clamp_low(const T &value, const T &low)
{
    T result = (value < low) ? low : value;
    return result;
}

int tmpl_use(int value)
{
    return tmpl_clamp_low(value, 0);
}
