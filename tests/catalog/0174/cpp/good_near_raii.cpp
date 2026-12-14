#include <stdio.h>
#include <memory>

namespace {
struct Closer {
    void operator()(FILE *stream) const { fclose(stream); }
};
using Stream = std::unique_ptr<FILE, Closer>;

int raii_bump(const char *path)
{
    int first = EOF;
    {
        Stream input(fopen(path, "r"));
        if (input) {
            first = getc(input.get());
        }
    }
    Stream output(fopen(path, "a"));
    return output ? fputc(first, output.get()) : -1;
}
}

int raii_entry(const char *path)
{
    return raii_bump(path);
}
