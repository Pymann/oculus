#include <cmath>

namespace example {

bool negative(float value)
{
    return std::signbit(value);
}

}  // namespace example
