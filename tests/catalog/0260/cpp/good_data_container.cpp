#include <vector>

std::size_t container_fill(int count)
{
    std::vector<int> items;
    for (int index = 0; index < count; ++index) {
        items.push_back(index);   // non-const member call
    }
    return items.size();
}
