#include <cerrno>
#include <cstdlib>

unsigned long plain_parse(const char *text)
{
    errno = 0;
    return std::strtoul(text, nullptr, 10);
}
