#include <cstdlib>
#include <cstddef>

template <typename T>
T tmpl_sum(const T *input, std::size_t count)
{
    T *work = static_cast<T *>(std::malloc(count * sizeof(T)));
    if (work == nullptr) {
        return T();
    }
    T total = T();
    for (std::size_t index = 0; index < count; ++index) {
        work[index] = input[index];
        total += work[index];
    }
    return total;
}

long tmpl_use(const long *input, std::size_t count)
{
    return tmpl_sum(input, count);
}
