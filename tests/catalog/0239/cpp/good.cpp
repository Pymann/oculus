#include <cstdio>

int count_lines(const char *name)
{
    std::FILE *file = std::fopen(name, "r");
    if (file == nullptr) {
        return -1;
    }
    int lines = 0;
    for (int ch = std::fgetc(file); ch != EOF; ch = std::fgetc(file)) {
        lines += (ch == '\n') ? 1 : 0;
    }
    (void)std::fclose(file);
    return lines;
}
