#include <cstdio>
#include <memory>

namespace {
struct Closer {
    void operator()(std::FILE *stream) const { std::fclose(stream); }
};

void write_twice(const char *path)
{
    std::unique_ptr<std::FILE, Closer> stream(std::fopen(path, "w"));
    if (!stream) {
        return;
    }
    std::fputs("one\n", stream.get());
    std::fputs("two\n", stream.get());
}
}

void raii_entry(const char *path)
{
    write_twice(path);
}
