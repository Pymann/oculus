#include <limits>

template <typename T>
T tmpl_twice(T value)
{
    return value * 2;
}

int tmpl_twice_top()
{
    return tmpl_twice(std::numeric_limits<int>::max());
}
