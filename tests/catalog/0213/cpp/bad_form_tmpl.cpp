#include <cstdio>

template <typename Unit>
int tmpl_count(std::FILE *stream)
{
    int count = 0;
    Unit unit = static_cast<Unit>(std::fgetc(stream));
    while (unit != EOF) {
        ++count;
        unit = static_cast<Unit>(std::fgetc(stream));
    }
    return count;
}

int tmpl_use(std::FILE *stream)
{
    return tmpl_count<char>(stream);
}
