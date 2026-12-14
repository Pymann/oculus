#include <cstddef>

class Channels {
public:
    std::ptrdiff_t spacing() const
    {
        return &right_[0] - &left_[0];   /* two member arrays */
    }

private:
    char left_[8] = {};
    char right_[8] = {};
};

std::ptrdiff_t method_use()
{
    return Channels().spacing();
}
