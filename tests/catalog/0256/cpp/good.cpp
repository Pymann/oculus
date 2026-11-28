#include <memory>

namespace example {

class Mask {
public:
    explicit Mask(unsigned bits) : bits_(bits) {}
    friend Mask operator&(const Mask &left, const Mask &right) { return Mask(left.bits_ & right.bits_); }
private:
    unsigned bits_;
};

const Mask *where(const Mask &mask) { return std::addressof(mask); }

}  // namespace example
