#include <array>

int std_array_third()
{
    const std::array<int, 4> values = { 1, 2, 3, 4 };
    const int *first = values.data();
    return first[2];
}
