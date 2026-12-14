#include <string>

const std::string &deleted_view(const std::string &text)
{
    return text;
}

const std::string &deleted_view(const std::string &&text) = delete;
