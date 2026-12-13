#include <cstdio>

static int reread(std::FILE *stream)
{
    std::fpos_t position;
    auto restore = [stream, &position]() { return std::fsetpos(stream, &position); };
    if (std::fgetpos(stream, &position) != 0) {
        return -1;
    }
    (void)std::getc(stream);
    return restore();
}
