#include <cstdio>

class MethodScanner {
public:
    explicit MethodScanner(std::FILE *stream) : stream_(stream), current_(0) {}
    bool next()
    {
        current_ = static_cast<char>(std::getc(stream_));
        return current_ != EOF;
    }
private:
    std::FILE *stream_;
    char current_;
};

int method_count(std::FILE *stream)
{
    MethodScanner scanner(stream);
    int count = 0;
    while (scanner.next()) {
        ++count;
    }
    return count;
}
