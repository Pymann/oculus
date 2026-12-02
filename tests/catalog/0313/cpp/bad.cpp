// expect-compile-error
#include <stdexcept>

void parse(int value) throw(std::invalid_argument)
{
    if (value < 0) {
        throw std::out_of_range("negative");
    }
}
