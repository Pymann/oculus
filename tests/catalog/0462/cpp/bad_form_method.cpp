#include <cstdint>
#include <sys/socket.h>
#include <sys/types.h>

class Session {
public:
    explicit Session(int sock) : sock_(sock) {}
    bool send_length(std::uint32_t length) const
    {
        std::uint32_t wire = length;
        return send(sock_, &wire, sizeof wire, 0) == static_cast<ssize_t>(sizeof wire);
    }

private:
    int sock_;
};
