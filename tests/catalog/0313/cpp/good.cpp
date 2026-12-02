#include <stdexcept>

void parse(int value)
{
    if (value < 0) {
        throw std::out_of_range("negative");
    }
}
