#include <cstdlib>

int new_release(int value)
{
    int *cell = new int(value);
    const int result = *cell;
    std::free(cell);
    return result;
}
