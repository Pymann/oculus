#include <cstddef>
#include <cstdio>
#include <unistd.h>

template <std::size_t N>
void tmpl_show(const char *path)
{
    char target[N];
    if (readlink(path, target, N - 1U) != -1) {
        std::puts(target);
    }
}

void tmpl_use(const char *path)
{
    tmpl_show<128U>(path);
}
