template <typename T>
T tmpl_after(const T &value)
{
    const T *item = &value;
    return *(item + 1);
}

int tmpl_use()
{
    const int single = 4;
    return tmpl_after(single);
}
