#include <cstdio>
#include <cstring>

namespace {
class LineReader {
public:
    explicit LineReader(std::FILE *stream) : stream_(stream), line_() {}
    bool next()
    {
        if (std::fgets(line_, static_cast<int>(sizeof line_), stream_) == nullptr) {
            return false;
        }
        const std::size_t length = std::strlen(line_);
        if ((length > 0U) && (line_[length - 1U] == '\n')) {
            line_[length - 1U] = '\0';
        }
        return true;
    }
private:
    std::FILE *stream_;
    char line_[100];
};
}

bool method_entry(std::FILE *stream)
{
    LineReader reader(stream);
    return reader.next();
}
