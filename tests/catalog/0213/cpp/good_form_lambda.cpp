#include <cstdio>

namespace {
int skip(std::FILE *stream)
{
    auto read = [stream]() { return std::getc(stream); };
    int skipped = 0;
    int value = read();
    while (value != EOF) {
        ++skipped;
        value = read();
    }
    return skipped;
}
}

int lambda_entry(std::FILE *stream)
{
    return skip(stream);
}
