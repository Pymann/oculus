template <typename T>
T tmpl_step(T &value)
{
    return (value += 1) * value;
}

long tmpl_use(long start)
{
    return tmpl_step(start);
}
