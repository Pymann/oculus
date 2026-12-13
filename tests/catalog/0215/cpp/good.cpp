#include <cerrno>
#include <cstdlib>

bool plain_parse(const char *text, unsigned long &out)
{
    errno = 0;
    out = std::strtoul(text, nullptr, 10);
    return errno == 0;
}
