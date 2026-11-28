#include <string_view>

namespace example {

std::size_t length(std::string_view text)
{
    return text.size();
}

}  // namespace example
