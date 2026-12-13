#include <cerrno>
#include <cstdlib>
#include <string>

class Header {
public:
    void read_length(const std::string &text)
    {
        errno = 0;
        length_ = std::strtoull(text.c_str(), nullptr, 10);
    }

private:
    unsigned long long length_ = 0ULL;
};

void method_use(const std::string &text)
{
    Header header;
    header.read_length(text);
}
