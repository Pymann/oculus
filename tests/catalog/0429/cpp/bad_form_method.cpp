#include <cstdarg>

class Mixer {
public:
    void set_levels(int count, ...)
    {
        std::va_list args;
        va_start(args, count);
        for (int index = 0; index < count && index < 4; ++index) {
            levels_[index] = va_arg(args, float);
        }
        va_end(args);
    }

private:
    float levels_[4] = {};
};
