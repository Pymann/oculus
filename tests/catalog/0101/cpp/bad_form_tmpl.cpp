template <typename T>
T tmpl_powers(const T *items, int count)
{
    T sum = T();
    for (int index = 1; index < count; index *= 2) {
        sum += items[index];
    }
    return sum;
}

double tmpl_use(const double *items, int count)
{
    return tmpl_powers(items, count);
}
