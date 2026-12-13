#include <cstdarg>

class Gauge {
public:
    void set_values(int count, ...)
    {
        std::va_list args;
        va_start(args, count);
        enabled_ = va_arg(args, int) != 0;
        ratio_ = static_cast<float>(va_arg(args, double));
        va_end(args);
        static_cast<void>(count);
    }

private:
    bool enabled_ = false;
    float ratio_ = 0.0F;
};
