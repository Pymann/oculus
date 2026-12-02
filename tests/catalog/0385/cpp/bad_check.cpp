#include <stdexcept>

int check(int value)
{
    if (value < 0) {
        throw std::invalid_argument("negative");
    }
    return value;
}

int checked_twice(int value)
{
    try {
        return check(value) + check(value + 1);
    } catch (const std::exception &) {
        throw;   /* passes it on */
    }
}
