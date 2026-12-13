#include <cstdio>
#include <cstdlib>
#include <memory>

int owner_set_port(int port)
{
    constexpr std::size_t size = 32U;
    std::unique_ptr<char[]> entry(new char[size]);
    (void)std::snprintf(entry.get(), size, "PORT=%d", port);
    const int result = putenv(entry.get());
    if (result == 0) {
        (void)entry.release();   /* the environment owns the buffer now */
    }
    return result;
}
