#include <cstdint>

class MethodPacket {
public:
    void set_length()
    {
        std::int32_t total = 70000;
        length_ = total;
    }

private:
    std::uint16_t length_ = 0;
};

void method_set_length(MethodPacket &packet)
{
    packet.set_length();
}
