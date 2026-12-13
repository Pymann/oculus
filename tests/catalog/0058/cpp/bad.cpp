#include <vector>

int vector_total(std::vector<int> &values)
{
    int total = 0;
    for (std::size_t index = 0; index < values.size(); ++index) {
        total += values[index];
    }
    return total;
}
