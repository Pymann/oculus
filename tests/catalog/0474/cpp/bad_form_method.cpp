#include <cstring>

class Header {
public:
    std::size_t name_length() const { return std::strlen(name_); }

private:
    char name_[4] = { 'R', 'I', 'F', 'F' };
};

std::size_t method_use()
{
    return Header().name_length();
}
