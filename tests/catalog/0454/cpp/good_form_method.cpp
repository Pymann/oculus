#include <cstdarg>

class Accumulator {
public:
    void add_all(int count, ...)
    {
        std::va_list args;
        va_start(args, count);
        for (int index = 0; index < count; ++index) {
            total_ += take(&args);
        }
        va_end(args);
    }

private:
    static int take(std::va_list *list) { return va_arg(*list, int); }
    int total_ = 0;
};
