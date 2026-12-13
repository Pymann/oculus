#include <limits>

template <typename T>
bool checked_twice(T value, T &result)
{
    if ((value > std::numeric_limits<T>::max() / 2) ||
        (value < std::numeric_limits<T>::min() / 2)) {
        return false;
    }
    result = value * 2;
    return true;
}

bool checked_twice_int(int value, int &result)
{
    return checked_twice(value, result);
}
