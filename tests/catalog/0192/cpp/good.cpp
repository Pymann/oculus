#include <stdexcept>

namespace example {

[[noreturn]] void stop()
{
    throw std::runtime_error("stop");
}

}  // namespace example
