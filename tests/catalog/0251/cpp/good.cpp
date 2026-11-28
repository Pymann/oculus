#include <cstdint>

namespace example {

bool all_clear(std::uint8_t mask)
{
    return static_cast<std::uint8_t>(~mask) == 0U;
}

}  // namespace example
