#include <cstring>

char *plain_duplicate(const char *text)
{
    char *copy = new char[std::strlen(text)];
    std::strcpy(copy, text);
    return copy;
}
