#include <string>
#include <string_view>

namespace example {

constexpr std::string_view greeting = "hello, world";

const std::string &name()
{
    static const std::string value("allocated at first call");
    return value;
}

}  // namespace example
