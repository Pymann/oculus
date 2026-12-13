#include <cerrno>
#include <cstdio>
#include <cstdlib>

bool parse_and_log(const char *text, long &value)
{
    errno = 0;
    value = std::strtol(text, nullptr, 10);
    const int error = errno;
    std::printf("value %ld\n", value);
    return error == 0;
}
