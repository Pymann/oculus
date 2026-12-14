template <typename T>
T tmpl_first_or_fail(const T *items, bool empty)
{
    const T *start = empty ? nullptr : items;
    return *start;
}

int tmpl_first_int(const int *items, bool empty)
{
    return tmpl_first_or_fail(items, empty);
}
