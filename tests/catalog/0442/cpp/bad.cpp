#include <cstddef>
#include <cstdlib>

double *grid_cells(std::size_t rows, std::size_t columns)
{
    return static_cast<double *>(std::malloc(rows * columns));
}
