#include <utility>
#include <vector>

struct Batch {
    std::vector<int> values;
};

std::size_t param_adopt(Batch &target, std::vector<int> values)
{
    target.values = std::move(values);
    return values.size();
}
