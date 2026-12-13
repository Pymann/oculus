#include <type_traits>

template <typename T>
bool constexpr_negative(T value)
{
    if constexpr (std::is_unsigned<T>::value) {
        return false;
    } else {
        return value < 0;
    }
}

bool constexpr_use(unsigned left, int right)
{
    return constexpr_negative(left) || constexpr_negative(right);
}
