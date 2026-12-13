template <typename T>
T tmpl_release(T *object)
{
    delete object;
    return *object;
}

long tmpl_use(long *value)
{
    return tmpl_release(value);
}
