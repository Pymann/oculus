#include <cstddef>

class Cursor {
public:
    void advance() { position_ = (position_ < buffer_ + 15) ? position_ + 1 : position_; }
    std::ptrdiff_t used() const { return position_ - buffer_; }

private:
    char buffer_[16] = {};
    char *position_ = buffer_;
};

std::ptrdiff_t cursor_use()
{
    Cursor cursor;
    cursor.advance();
    return cursor.used();
}
