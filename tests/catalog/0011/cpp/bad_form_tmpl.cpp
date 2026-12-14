template <typename T>
T tmpl_increment(T value)
{
    value + 1;
    return value;
}

int tmpl_use(int input)
{
    return tmpl_increment(input);
}
