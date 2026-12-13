#include <cstring>
#include <unistd.h>

class MethodPacket {
public:
    MethodPacket(char type, int size) : type_(type), size_(size) {}

    ssize_t send_to(int handle) const
    {
        unsigned char bytes[1 + sizeof size_];
        bytes[0] = static_cast<unsigned char>(type_);
        std::memcpy(bytes + 1, &size_, sizeof size_);
        return write(handle, bytes, sizeof bytes);   /* fields only, no padding */
    }

private:
    char type_;
    int size_;
};

ssize_t method_send(int handle)
{
    const MethodPacket packet('m', 64);
    return packet.send_to(handle);
}
