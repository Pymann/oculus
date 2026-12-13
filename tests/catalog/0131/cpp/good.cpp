#include <cstddef>
#include <iterator>

std::ptrdiff_t good_count()
{
    int values[6] = { 1, 2, 3, 4, 5, 6 };
    return std::distance(std::begin(values), std::end(values));
}
