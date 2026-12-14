#include <cstring>

std::size_t plain_length()
{
    const char code[3] = { 'a', 'b', 'c' };
    return std::strlen(code);
}
