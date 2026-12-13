#include <array>
#include <cstdio>
#include <string>

static std::string read_or_empty(std::FILE *stream)
{
    std::array<char, 128> line{};
    if (std::fgets(line.data(), static_cast<int>(line.size()), stream) == nullptr) {
        line.fill('\0');
    }
    return std::string(line.data());
}
