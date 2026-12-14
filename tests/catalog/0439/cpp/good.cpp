#include <limits>

int to_int(double value)
{
    if ((value >= static_cast<double>(std::numeric_limits<int>::min())) &&
        (value <= static_cast<double>(std::numeric_limits<int>::max()))) {
        return static_cast<int>(value);
    }
    return 0;
}
