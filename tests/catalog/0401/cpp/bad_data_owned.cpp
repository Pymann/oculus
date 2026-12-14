#include <memory>

int owned_second()
{
    const std::unique_ptr<int> value = std::make_unique<int>(3);
    return *(value.get() + 1);
}
