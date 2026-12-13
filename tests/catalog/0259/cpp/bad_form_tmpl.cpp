template <typename T>
T tmpl_sum_nonzero(const T *items, int count)
{
    T sum = T();
    int index = count;
    while (index > 0) {
        index--;
        if (items[index] == T()) {
            continue;
        }
        sum += items[index];
    }
    return sum;
}

long tmpl_use(const long *items, int count)
{
    return tmpl_sum_nonzero(items, count);
}
