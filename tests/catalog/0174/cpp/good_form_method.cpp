#include <stdio.h>

namespace {
class Updater {
public:
    explicit Updater(const char *path) : stream_(fopen(path, "r+")) {}
    ~Updater()
    {
        if (stream_ != nullptr) {
            fclose(stream_);
        }
    }
    Updater(const Updater &) = delete;
    Updater &operator=(const Updater &) = delete;
    int touch()
    {
        return (stream_ != nullptr) ? fputc('x', stream_) : -1;
    }
private:
    FILE *stream_;
};
}

int update_entry(const char *path)
{
    Updater updater(path);
    return updater.touch();
}
