#include <cstdio>
#include <cstring>

class LineReader {
public:
    explicit LineReader(std::FILE *stream) : stream_(stream), line_() {}
    std::size_t next_length()
    {
        if (std::fgets(line_, sizeof line_, stream_) == nullptr) {
            line_[0] = '\0';
            return 0U;
        }
        return std::strlen(line_);
    }
private:
    std::FILE *stream_;
    char line_[128];
};

std::size_t method_read(std::FILE *stream)
{
    LineReader reader(stream);
    return reader.next_length();
}
