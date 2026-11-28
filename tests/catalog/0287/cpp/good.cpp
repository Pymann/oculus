#include <string>

namespace example {

// One fundamental-type argument: the constructor is explicit.
class Timeout {
public:
    explicit Timeout(int milliseconds) : ms_(milliseconds) {}
    Timeout(const Timeout &other) = default;
    Timeout(Timeout &&other) = default;
    Timeout &operator=(const Timeout &other) = default;
    Timeout &operator=(Timeout &&other) = default;
    ~Timeout() = default;
private:
    int ms_;
};

// A class-type argument does not need explicit.
class Name {
public:
    Name(std::string text) : text_(std::move(text)) {}   /* class type argument */
private:
    std::string text_;
};

}  // namespace example
