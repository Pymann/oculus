#include <vector>

namespace example {

bool append(std::vector<int> &items, int value) noexcept
{
    bool result = false;
    try {
        items.push_back(value);
        result = true;
    } catch (...) {
        result = false;
    }
    return result;
}

std::size_t count(const std::vector<int> &items) noexcept
{
    return items.size();
}

}  // namespace example
