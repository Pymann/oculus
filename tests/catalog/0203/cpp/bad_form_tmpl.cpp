#include <cstring>

template <typename T>
void tmpl_clear(T &item)
{
    std::memset(&item, 0, 2U * sizeof item);
}

int tmpl_use()
{
    int value = 5;
    tmpl_clear(value);
    return value;
}
