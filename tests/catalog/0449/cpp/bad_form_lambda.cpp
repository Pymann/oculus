#include <cstdlib>

struct Point3 {
    double x;
    double y;
    double z;
};

Point3 *lambda_points(std::size_t count)
{
    auto allocate = [](std::size_t n) {
        return static_cast<Point3 *>(std::malloc(n * sizeof(Point3)));
    };
    return allocate(count);
}
