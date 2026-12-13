template <typename T>
bool tmpl_lower(const T *left, const T *right)
{
    return left < right;
}

bool tmpl_use()
{
    double a = 1.0;
    double b = 2.0;
    return tmpl_lower(&a, &b);
}
