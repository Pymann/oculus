#include <string>

std::string string_copy(const char *text)
{
    std::string copy(text);   /* std::string keeps its own terminator */
    return copy;
}
