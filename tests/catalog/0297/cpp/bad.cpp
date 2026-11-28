#include "primary.hpp"

namespace example {

template <>
struct Traits<int> { static constexpr bool special = true; };

}  // namespace example
