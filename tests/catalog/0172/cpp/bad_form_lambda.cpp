#include <cstdio>

int lambda_count_lines(const char *path)
{
    auto count = [](const char *name) {
        std::FILE *input = std::fopen(name, "r");
        if (input == nullptr) {
            return -1;
        }
        int lines = 0;
        for (int item = std::getc(input); item != EOF; item = std::getc(input)) {
            lines += (item == '\n') ? 1 : 0;
        }
        return lines;
    };
    return count(path);
}
