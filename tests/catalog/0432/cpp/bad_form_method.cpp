#include <cstdio>
#include <cstring>

class MethodLineReader {
public:
    explicit MethodLineReader(std::FILE *stream) : stream_(stream), line_() {}
    bool next()
    {
        if (std::fgets(line_, static_cast<int>(sizeof line_), stream_) == nullptr) {
            return false;
        }
        line_[std::strlen(line_) - 1U] = '\0';
        return true;
    }
private:
    std::FILE *stream_;
    char line_[100];
};

bool method_next(std::FILE *stream)
{
    MethodLineReader reader(stream);
    return reader.next();
}
