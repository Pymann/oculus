#include <cstdint>
#include <sys/socket.h>
#include <sys/types.h>

std::uint16_t lambda_read_code(int sock)
{
    auto read_code = [sock]() -> std::uint16_t {
        std::uint16_t code = 0;
        if (recv(sock, &code, sizeof code, MSG_WAITALL) != static_cast<ssize_t>(sizeof code)) {
            return 0;
        }
        return code;
    };
    return read_code();
}
