#include <cstdio>
#include <cstring>

void lambda_read(char *buffer, int size, std::FILE *stream)
{
    auto chop = [](char *text) { text[std::strlen(text) - 1U] = '\0'; };
    if (std::fgets(buffer, size, stream) != nullptr) {
        chop(buffer);
    }
}
