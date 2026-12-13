#include <cerrno>
#include <cstdlib>
#include <stdexcept>
#include <string>

class Header {
public:
    void read_length(const std::string &text)
    {
        errno = 0;
        length_ = std::strtoull(text.c_str(), nullptr, 10);
        if (errno == ERANGE) {
            throw std::out_of_range("length");
        }
    }

private:
    unsigned long long length_ = 0ULL;
};
