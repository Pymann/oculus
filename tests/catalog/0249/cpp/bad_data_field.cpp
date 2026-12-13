#include <cstdint>
#include <cstring>

struct Point {
    float x;
    float y;
};

std::uint32_t field_hash(const Point &point)
{
    std::uint32_t hx;
    std::uint32_t hy;
    std::memcpy(&hx, &point.x, sizeof hx);
    std::memcpy(&hy, &point.y, sizeof hy);
    return hx ^ (hy << 1);
}
