#include <stdexcept>

void require_positive(int value)
{
    int doubled = value * 2;
    if (doubled <= 0) {
        throw std::invalid_argument("value must be positive");
    }
}
