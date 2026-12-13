#include <cstdio>

void lambda_write(const char *path)
{
    std::FILE *stream = std::fopen(path, "rb");
    if (stream == nullptr) {
        return;
    }
    auto put = [stream](int byte) { return std::fputc(byte, stream); };
    put('a');
    std::fclose(stream);
}
