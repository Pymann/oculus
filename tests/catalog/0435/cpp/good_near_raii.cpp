#include <cstdio>

class PositionGuard {
public:
    explicit PositionGuard(std::FILE *stream) : stream_(stream), position_(), valid_(false)
    {
        valid_ = (std::fgetpos(stream_, &position_) == 0);
    }
    ~PositionGuard()
    {
        if (valid_) {
            (void)std::fsetpos(stream_, &position_);
        }
    }
    PositionGuard(const PositionGuard &) = delete;
    PositionGuard &operator=(const PositionGuard &) = delete;
private:
    std::FILE *stream_;
    std::fpos_t position_;
    bool valid_;
};

static int peek(std::FILE *stream)
{
    const PositionGuard guard(stream);
    return std::getc(stream);
}
