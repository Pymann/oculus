#include <cstddef>
#include <cstring>

class MethodBuffer {
public:
    MethodBuffer(std::size_t count, std::size_t width) : count_(count), width_(width) {}

    void clear(unsigned char *storage) const
    {
        std::memset(storage, 0, count_ * width_);
    }

private:
    std::size_t count_;
    std::size_t width_;
};

void method_clear(unsigned char *storage, std::size_t count, std::size_t width)
{
    MethodBuffer(count, width).clear(storage);
}
