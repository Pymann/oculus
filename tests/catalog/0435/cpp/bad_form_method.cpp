#include <cstdio>
#include <cstring>

class Cursor {
public:
    explicit Cursor(std::FILE *stream) : stream_(stream)
    {
        (void)std::memset(&start_, 0, sizeof start_);
    }
    int restart() { return std::fsetpos(stream_, &start_); }
private:
    std::FILE *stream_;
    std::fpos_t start_;
};

int method_restart(std::FILE *stream)
{
    Cursor cursor(stream);
    return cursor.restart();
}
