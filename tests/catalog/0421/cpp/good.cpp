#include <cerrno>
#include <cstdlib>

bool port_of(const char *text, int &port)
{
    char *end = nullptr;
    errno = 0;
    const long value = std::strtol(text, &end, 10);
    if ((errno != 0) || (end == text) || (*end != '\0') || (value < 0L) || (value > 65535L)) {
        return false;
    }
    port = static_cast<int>(value);
    return true;
}
