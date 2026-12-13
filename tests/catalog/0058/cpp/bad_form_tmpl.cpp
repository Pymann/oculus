template <typename T>
T tmpl_first(T *items)
{
    return items[0];
}

int tmpl_use(int *items)
{
    items[1] = 0;
    return tmpl_first(items);
}
