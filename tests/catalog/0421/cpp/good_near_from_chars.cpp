#include <charconv>
#include <string_view>
#include <system_error>

bool from_chars_count(std::string_view text, unsigned int &count)
{
    const char *const last = text.data() + text.size();
    const std::from_chars_result result = std::from_chars(text.data(), last, count);
    return (result.ec == std::errc()) && (result.ptr == last);
}
