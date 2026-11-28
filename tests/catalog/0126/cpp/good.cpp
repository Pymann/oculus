#include <algorithm>
#include <vector>

namespace example {

void cleanup(std::vector<int> &values)
{
    values.erase(std::remove(values.begin(), values.end(), 0), values.end());
    values.clear();
}

}  // namespace example
