#include <cstdio>
#include <cstring>

template <typename Position>
int jump_to_zero(std::FILE *stream)
{
    Position position;
    (void)std::memset(&position, 0, sizeof position);
    return std::fsetpos(stream, &position);
}

int tmpl_jump(std::FILE *stream)
{
    return jump_to_zero<std::fpos_t>(stream);
}
