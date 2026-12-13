#include <cstring>

std::size_t void_cast(const char *text, int unused)
{
    static_cast<void>(unused);
    (void)std::strlen(text);
    return 0;
}
