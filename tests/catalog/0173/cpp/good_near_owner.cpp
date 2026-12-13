#include <cstdlib>
#include <vector>

void owner_fill(std::size_t count)
{
    std::vector<int> values(count, 0);
    int *raw = static_cast<int *>(std::calloc(count, sizeof(int)));
    if (raw != nullptr && !values.empty()) {
        raw[0] = values[0];
    }
    std::free(raw);        // from calloc; the vector releases its own storage
}
