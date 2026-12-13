#include <cstddef>

template <typename T>
std::ptrdiff_t tmpl_between(const T *from, const T *to)
{
    return to - from;
}

std::ptrdiff_t tmpl_use()
{
    long low[4] = {};
    long high[4] = {};
    return tmpl_between<long>(low, high);
}
