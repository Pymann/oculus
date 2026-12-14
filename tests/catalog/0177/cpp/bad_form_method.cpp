#include <cstdio>

class MethodLog {
public:
    explicit MethodLog(std::FILE *stream) : stream_(stream) {}
    void finish()
    {
        std::fclose(stream_);
        std::fputs("closed\n", stream_);
    }
private:
    std::FILE *stream_;
};

void method_finish(std::FILE *stream)
{
    MethodLog log(stream);
    log.finish();
}
