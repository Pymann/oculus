#include <utility>

namespace example {

class Buffer {
public:
    Buffer() = default;
    Buffer(const Buffer &) = delete;
    Buffer(Buffer &&other) noexcept : size_(std::exchange(other.size_, 0)) {}
    Buffer &operator=(const Buffer &) = delete;
    Buffer &operator=(Buffer &&other) = default;
    ~Buffer() {}
    friend void swap(Buffer &left, Buffer &right) noexcept { std::swap(left.size_, right.size_); }
private:
    int size_ = 0;
};

}  // namespace example
