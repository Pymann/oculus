#include <cerrno>
#include <cstdlib>

long plain_parse(const char *text)
{
    errno = 0;
    const long value = std::strtol(text, nullptr, 10);
    return (errno == ERANGE) ? 0L : value;
}
