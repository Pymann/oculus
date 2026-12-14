#include <string>
#include <utility>

std::string &&rvalue_pass(std::string &&text)
{
    return std::move(text);
}
