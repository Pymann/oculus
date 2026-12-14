#include <cstdio>

template <typename T>
void tmpl_dump(const char *path, const T &value)
{
    std::FILE *stream = std::fopen(path, "r");
    if (stream != nullptr) {
        std::fwrite(&value, sizeof value, 1U, stream);
        std::fclose(stream);
    }
}

void tmpl_use(const char *path)
{
    tmpl_dump(path, 42L);
}
