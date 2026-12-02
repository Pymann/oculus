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
        throw;   /* passes it on: main catches it */
    }
}

int quiet(int value)
{
    try {
        return check(value);
    } catch (...) {
        return 0;
    }
}

int never_called(int value)
{
    if (value > 100) {
        throw std::overflow_error("large");   /* no path from main reaches it */
    }
    return value;
}
