#include <cstdio>
#include <memory>

namespace {

struct FileCloser {
    void operator()(std::FILE *stream) const { std::fclose(stream); }
};

}  // namespace

int raii_first_char(const char *path)
{
    std::unique_ptr<std::FILE, FileCloser> input(std::fopen(path, "r"));
    if (!input) {
        return -1;
    }
    return std::getc(input.get());
}
