#include <cstdio>

class LogFile {
public:
    LogFile() : stream_(nullptr) {}
    ~LogFile()
    {
        if (stream_ != nullptr) {
            std::fclose(stream_);
        }
    }
    bool open(const char *path)
    {
        std::FILE *stream = std::fopen(path, "a");
        if (stream == nullptr) {
            return false;
        }
        stream_ = stream;   // the member outlives the call; the destructor closes it
        return true;
    }

private:
    LogFile(const LogFile &);
    LogFile &operator=(const LogFile &);
    std::FILE *stream_;
};
