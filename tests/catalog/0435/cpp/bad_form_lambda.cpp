#include <cstdio>

int lambda_sync(const char *first_name, const char *second_name)
{
    std::FILE *first = std::fopen(first_name, "r");
    std::FILE *second = std::fopen(second_name, "r");
    int result = -1;
    if ((first != nullptr) && (second != nullptr)) {
        std::fpos_t position;
        auto mark = [&position](std::FILE *stream) { return std::fgetpos(stream, &position); };
        if (mark(first) == 0) {
            result = std::fsetpos(second, &position);
        }
    }
    if (first != nullptr) {
        (void)std::fclose(first);
    }
    if (second != nullptr) {
        (void)std::fclose(second);
    }
    return result;
}
