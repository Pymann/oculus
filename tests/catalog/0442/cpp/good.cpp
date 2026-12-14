#include <cstddef>
#include <cstdlib>
#include <limits>

double *grid_cells(std::size_t rows, std::size_t columns)
{
    if ((columns != 0U) && (rows > std::numeric_limits<std::size_t>::max() / columns)) {
        return nullptr;
    }
    return static_cast<double *>(std::malloc(rows * columns));
}
