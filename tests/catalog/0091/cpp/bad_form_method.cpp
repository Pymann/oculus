#include <cstdint>

class Register {
public:
    std::uint32_t overflow_bit() const { return value_ & (std::uint32_t{1U} << width); }

private:
    static constexpr unsigned width = 32U;
    std::uint32_t value_ = 0U;
};

std::uint32_t method_probe()
{
    const Register reg;
    return reg.overflow_bit();
}
