#include <cstddef>
#include <vector>

std::vector<double> raii_grid(std::size_t rows)
{
    std::vector<double> cells(rows);   /* the container computes and checks the length */
    return cells;
}
