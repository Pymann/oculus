#include <cstddef>
#include <memory>

int owned_array_second()
{
    const std::size_t count = 4U;
    const std::unique_ptr<int[]> values = std::make_unique<int[]>(count);
    return *(values.get() + 1);
}
