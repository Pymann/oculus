template <typename T>
T tmpl_read_later(T seed)
{
    const T *pointer;
    {
        T value = seed + seed;
        pointer = &value;
    }
    return *pointer;
}

double tmpl_use(double seed)
{
    return tmpl_read_later(seed);
}
