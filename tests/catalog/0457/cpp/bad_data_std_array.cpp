#include <array>
#include <cstdio>
#include <cstdlib>

int std_array_set_port(int port)
{
    std::array<char, 32> entry{};
    (void)std::snprintf(entry.data(), entry.size(), "PORT=%d", port);
    return putenv(entry.data());
}
