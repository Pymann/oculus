#include <cstdio>

int local_rewind(std::FILE *stream)
{
    std::fpos_t position{};
    (void)std::getc(stream);
    return std::fsetpos(stream, &position);
}
