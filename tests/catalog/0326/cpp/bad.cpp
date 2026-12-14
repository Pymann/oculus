#include <string>

std::size_t label_length(const std::string &name)
{
    std::size_t length = 0;
    length = name.size();
    length = name.size() + 1;
    return length;
}
