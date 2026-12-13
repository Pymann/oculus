#include <cstdio>

namespace {
void copy_first(const char *from)
{
    std::FILE *input = std::fopen(from, "r");
    if (input == nullptr) {
        return;
    }
    auto put = [](int byte) { return std::fputc(byte, stdout); };
    put(std::getc(input));
    std::fclose(input);
}
}

void lambda_entry(const char *from)
{
    copy_first(from);
}
