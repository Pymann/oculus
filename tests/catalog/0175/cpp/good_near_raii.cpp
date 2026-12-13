#include <cstdio>
#include <memory>

namespace {
struct Closer {
    void operator()(std::FILE *stream) const { std::fclose(stream); }
};

void append_value(const char *path, int value)
{
    std::unique_ptr<std::FILE, Closer> stream(std::fopen(path, "a"));
    if (stream) {
        std::fprintf(stream.get(), "%d\n", value);
    }
}
}

void raii_entry(const char *path)
{
    append_value(path, 1);
}
