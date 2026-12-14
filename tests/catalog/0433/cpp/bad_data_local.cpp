#include <cstdio>
#include <string>

std::string local_last_line(std::FILE *stream)
{
    char line[128];
    while (std::fgets(line, sizeof line, stream) != nullptr) {
    }
    return std::string(line);
}
