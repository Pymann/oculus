#include <cstdio>

int lambda_skip(std::FILE *stream)
{
    auto finished = [](char value) { return value == EOF; };
    int skipped = 0;
    while (!finished(static_cast<char>(std::getc(stream)))) {
        ++skipped;
    }
    return skipped;
}
