#include <cstddef>
#include <cstdlib>

void *lambda_table(std::size_t count, std::size_t width)
{
    auto bytes = [](std::size_t n, std::size_t w) { return n * w; };
    return std::malloc(bytes(count, width));
}
