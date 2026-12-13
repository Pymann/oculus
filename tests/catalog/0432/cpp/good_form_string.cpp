#include <cstdio>
#include <string>

namespace {
std::string read_line(std::FILE *stream)
{
    char buffer[64];
    std::string line;
    if (std::fgets(buffer, static_cast<int>(sizeof buffer), stream) != nullptr) {
        line = buffer;
        if (!line.empty() && (line.back() == '\n')) {
            line.pop_back();
        }
    }
    return line;
}
}

std::size_t string_entry(std::FILE *stream)
{
    return read_line(stream).size();
}
