#include <cstdio>

static void echo_lines(std::FILE *stream)
{
    char line[80];
    auto echo = [&line]() { (void)std::fputs(line, stdout); };
    while (std::fgets(line, sizeof line, stream) != nullptr) {
        echo();
    }
}
