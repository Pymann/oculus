template <typename T, int N>
T tmpl_after_last(const T (&values)[N])
{
    return values[N];
}

int tmpl_use()
{
    const int values[3] = { 1, 2, 3 };
    return tmpl_after_last(values);
}
