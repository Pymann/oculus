#include <array>
#include <cstdio>
#include <cstdlib>

int static_set_port(int port)
{
    static std::array<char, 32> entry{};
    (void)std::snprintf(entry.data(), entry.size(), "PORT=%d", port);
    return putenv(entry.data());
}
