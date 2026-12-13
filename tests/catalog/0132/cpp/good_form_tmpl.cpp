#include <cstddef>

template <typename T, std::size_t N>
bool tmpl_contains(const T (&values)[N], const T *item)
{
    return (item >= values) && (item < values + N);
}

bool contains_use()
{
    int values[4] = { 1, 2, 3, 4 };
    return tmpl_contains(values, &values[2]);
}
