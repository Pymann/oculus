#include <cstdlib>

template <typename T, int N>
void tmpl_clear(T (&items)[N])
{
    for (int index = 0; index < N; ++index) {
        items[index] = T();
    }
    std::free(items);
}

void tmpl_use()
{
    double values[4];
    tmpl_clear(values);
}
