#include <cstdio>
#include <memory>

struct FileCloser {
    void operator()(std::FILE *file) const
    {
        (void)std::fclose(file);
    }
};

bool raii_first_byte(const char *name, int &value)
{
    std::FILE *raw = std::fopen(name, "rb");
    if (raw == nullptr) {
        return false;
    }
    const std::unique_ptr<std::FILE, FileCloser> file(raw);
    value = std::fgetc(file.get());
    return value != EOF;
}
