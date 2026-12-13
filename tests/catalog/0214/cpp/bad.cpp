#include <cerrno>
#include <cstdlib>

long plain_parse(const char *text)
{
    const long value = std::strtol(text, nullptr, 10);
    return (errno == ERANGE) ? 0L : value;
}
