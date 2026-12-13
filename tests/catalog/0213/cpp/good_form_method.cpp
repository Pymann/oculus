#include <cstdio>

namespace {
class Scanner {
public:
    explicit Scanner(std::FILE *stream) : stream_(stream), current_(0) {}
    bool next()
    {
        current_ = std::getc(stream_);
        return current_ != EOF;
    }
    char value() const { return static_cast<char>(current_); }
private:
    std::FILE *stream_;
    int current_;
};
}

int method_entry(std::FILE *stream)
{
    Scanner scanner(stream);
    int sum = 0;
    while (scanner.next()) {
        sum += scanner.value();
    }
    return sum;
}
