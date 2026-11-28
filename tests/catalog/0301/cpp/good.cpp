#include <stdexcept>

namespace example {

void fail()
{
    throw std::runtime_error("failure");
}

}  // namespace example
