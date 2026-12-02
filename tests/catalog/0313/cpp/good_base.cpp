// expect-compile-error
#include <stdexcept>

void check(int value) throw(std::logic_error)
{
    if (value < 0) {
        throw std::invalid_argument("negative");   /* a logic_error */
    }
    try {
        if (value > 100) {
            throw std::overflow_error("large");
        }
    } catch (const std::overflow_error &) {
        /* handled here */
    }
}
