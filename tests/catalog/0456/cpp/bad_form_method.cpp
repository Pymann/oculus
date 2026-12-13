#include <cstring>
#include <unistd.h>

class Link {
public:
    explicit Link(const char *path)
    {
        if (readlink(path, target_, sizeof target_ - 1U) != -1) {
            length_ = std::strlen(target_);
        }
    }
    std::size_t length() const { return length_; }

private:
    char target_[256];
    std::size_t length_ = 0U;
};

std::size_t method_use(const char *path)
{
    return Link(path).length();
}
