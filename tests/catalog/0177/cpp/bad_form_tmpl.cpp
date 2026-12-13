#include <cstdio>

template <typename T>
void tmpl_write_close(std::FILE *stream, const T &value)
{
    std::fclose(stream);
    std::fwrite(&value, sizeof value, 1U, stream);
}

void tmpl_use(std::FILE *stream)
{
    tmpl_write_close(stream, 7);
}
