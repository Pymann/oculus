#include <cstdint>
#include <cstring>

class Gain {
public:
    explicit Gain(float level) : level_(level) {}

    std::uint32_t raw() const
    {
        std::uint32_t bits;
        std::memcpy(&bits, &level_, sizeof bits);
        return bits;
    }

private:
    float level_;
};

std::uint32_t method_raw(float level)
{
    return Gain(level).raw();
}
