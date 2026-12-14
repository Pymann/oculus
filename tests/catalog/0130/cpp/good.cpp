#include <cstddef>

template <typename T, std::size_t N>
T good_last(const T (&values)[N])
{
    return values[N - 1U];
}

int good_use()
{
    const int values[3] = { 1, 2, 3 };
    return good_last(values);
}
