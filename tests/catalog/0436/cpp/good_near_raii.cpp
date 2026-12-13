#include <cstdio>
#include <memory>

struct FileCloser {
    void operator()(std::FILE *stream) const { (void)std::fclose(stream); }
};

using FilePtr = std::unique_ptr<std::FILE, FileCloser>;

static FilePtr create_report(const char *path)
{
    return FilePtr(std::fopen(path, "wx"));
}
