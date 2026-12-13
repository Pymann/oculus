#include <cstring>

class Label {
public:
    std::size_t length() const { return std::strlen(text_); }

private:
    char text_[5] = "RIFF";
};

std::size_t label_use()
{
    return Label().length();
}
