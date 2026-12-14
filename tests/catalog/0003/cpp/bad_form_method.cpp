#include <cstddef>

class Buffer {
public:
    explicit Buffer(std::size_t size) : data_(new char[size]) {}
    ~Buffer() { delete data_; }

private:
    Buffer(const Buffer &);
    Buffer &operator=(const Buffer &);
    char *data_;
};

void method_use_buffer()
{
    Buffer buffer(16);
}
