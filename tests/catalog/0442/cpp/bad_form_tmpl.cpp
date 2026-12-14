#include <cstddef>
#include <cstring>

template <typename T>
void tmpl_copy(T *target, const T *source, std::size_t count)
{
    std::memcpy(target, source, count * sizeof(T));
}

void tmpl_copy_longs(long *target, const long *source, std::size_t count)
{
    tmpl_copy(target, source, count);
}
