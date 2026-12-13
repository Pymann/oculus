#include <cstdlib>
#include <limits>

template <typename T>
T *tmpl_array(std::size_t count)
{
    if (count == 0 || count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
        return nullptr;
    }
    return static_cast<T *>(std::malloc(count * sizeof(T)));
}

double *tmpl_doubles(std::size_t count)
{
    return tmpl_array<double>(count);
}
