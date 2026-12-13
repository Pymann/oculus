#include <cstdio>
#include <string>

template <std::size_t Size>
std::string read_into(char (&buffer)[Size], std::FILE *stream)
{
    if (std::fgets(buffer, static_cast<int>(Size), stream) == nullptr) {
        return std::string(buffer);
    }
    return std::string(buffer);
}

std::string tmpl_read(std::FILE *stream)
{
    char line[64];
    return read_into(line, stream);
}
