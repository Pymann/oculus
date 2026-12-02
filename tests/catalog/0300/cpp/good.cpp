#include <stdexcept>

int find(const int *values, int count, int wanted)
{
    for (int i = 0; i < count; ++i) {
        if (values[i] == wanted) {
            return i;
        }
    }
    throw std::out_of_range("not found");   /* the caller handles it */
}

int find_or_default(const int *values, int count, int wanted)
{
    try {
        return find(values, count, wanted);
    } catch (const std::out_of_range &) {
        return -1;
    }
}

void check(int value)
{
    try {
        if (value < 0) {
            throw std::invalid_argument("negative");
        }
    } catch (const std::exception &) {
        throw;   /* passed on: not caught here */
    }
}
