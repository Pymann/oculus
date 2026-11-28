#include <charconv>
#include <string_view>
#include <system_error>

namespace example {

bool parse(std::string_view text, long &value)
{
    const char *const last = &text.data()[text.size()];
    const auto result = std::from_chars(text.data(), last, value);
    return result.ec == std::errc();
}

}  // namespace example
