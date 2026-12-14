#include <cstring>
#include <unistd.h>

class Resolved {
public:
    explicit Resolved(const char *path)
    {
        const ssize_t length = readlink(path, target_, sizeof target_ - 1U);
        if (length != -1) {
            target_[length] = '\0';
            length_ = std::strlen(target_);
        }
    }
    std::size_t length() const { return length_; }

private:
    char target_[256] = {};
    std::size_t length_ = 0U;
};

std::size_t resolved_use(const char *path)
{
    return Resolved(path).length();
}
