#include <string>

std::size_t string_width(int extra)
{
    std::string title = "Summary";
    return title.size() + static_cast<std::size_t>(extra);
}
