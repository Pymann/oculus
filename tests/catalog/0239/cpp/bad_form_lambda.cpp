#include <cstdio>

void lambda_log(const char *name, const char *text)
{
    auto append = [name](const char *line) {
        std::FILE *file = std::fopen(name, "a");
        (void)std::fputs(line, file);
        (void)std::fclose(file);
    };
    append(text);
}
