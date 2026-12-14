#include <algorithm>
#include <vector>

std::vector<int> generate_sequence(int count)
{
    std::vector<int> values(static_cast<std::size_t>(count));
    int next = 0;
    std::generate(values.begin(), values.end(), [&next]() { return next++; });
    return values;
}
