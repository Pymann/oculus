#include <cstring>

char *good_duplicate(const char *text)
{
    const std::size_t size = std::strlen(text) + 1U;
    char *copy = new char[size];
    std::memcpy(copy, text, size);
    return copy;
}
