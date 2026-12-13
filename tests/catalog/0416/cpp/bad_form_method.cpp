#include <unistd.h>

class MethodPacket {
public:
    MethodPacket(char type, int size) : type_(type), size_(size) {}

    ssize_t send_to(int handle) const
    {
        MethodPacket copy(type_, size_);
        return write(handle, &copy, sizeof copy);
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
