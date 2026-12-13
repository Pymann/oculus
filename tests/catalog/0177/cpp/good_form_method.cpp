#include <cstdio>

namespace {
class Log {
public:
    explicit Log(std::FILE *stream) : stream_(stream) {}
    void close()
    {
        if (stream_ != nullptr) {
            std::fclose(stream_);
            stream_ = nullptr;
        }
    }
    void write(const char *text)
    {
        if (stream_ != nullptr) {
            std::fputs(text, stream_);
        }
    }
private:
    std::FILE *stream_;
};
}

void method_entry(std::FILE *stream)
{
    Log log(stream);
    log.close();
    log.write("ignored\n");
    log.close();
}
