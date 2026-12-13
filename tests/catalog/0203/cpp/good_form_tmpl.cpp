#include <cstddef>
#include <cstring>

template <std::size_t N>
bool tmpl_store(char (&target)[N], const char *source)
{
    if (std::strlen(source) >= N) {
        return false;
    }
    std::strcpy(target, source);
    return true;
}

bool store_use(const char *source)
{
    char buffer[16];
    return tmpl_store(buffer, source);
}
