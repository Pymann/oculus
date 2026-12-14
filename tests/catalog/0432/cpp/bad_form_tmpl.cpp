#include <cstdio>
#include <cstring>

template <std::size_t N>
bool tmpl_read(char (&line)[N], std::FILE *stream)
{
    if (std::fgets(line, static_cast<int>(N), stream) == nullptr) {
        return false;
    }
    line[std::strlen(line) - 1U] = '\0';
    return true;
}

bool tmpl_use(std::FILE *stream)
{
    char line[32];
    return tmpl_read(line, stream);
}
