#include <cstdio>

class MethodSettings {
public:
    explicit MethodSettings(const char *path) : stream_(std::fopen(path, "r")) {}
    ~MethodSettings()
    {
        if (stream_ != nullptr) {
            std::fclose(stream_);
        }
    }
    MethodSettings(const MethodSettings &) = delete;
    MethodSettings &operator=(const MethodSettings &) = delete;
    void store(int value)
    {
        if (stream_ != nullptr) {
            std::fprintf(stream_, "%d\n", value);
        }
    }
private:
    std::FILE *stream_;
};

void method_store(const char *path)
{
    MethodSettings settings(path);
    settings.store(3);
}
