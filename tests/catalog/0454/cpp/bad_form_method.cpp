#include <cstdarg>

class Recorder {
public:
    void record(int count, ...)
    {
        std::va_list args;
        if (count > 0) {
            va_start(args, count);
            va_end(args);
        }
        last_ = va_arg(args, int);
    }

private:
    int last_ = 0;
};
