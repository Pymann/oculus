#include <stdexcept>

namespace example {

void fail()
{
    throw std::logic_error("no value");
}

}  // namespace example
