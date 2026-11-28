#include <typeinfo>

namespace example {

// A polymorphic class.
struct Shape {
    Shape() = default;
    Shape(const Shape &) = delete;
    Shape(Shape &&) = delete;
    Shape &operator=(const Shape &) = delete;
    Shape &operator=(Shape &&) = delete;
    virtual ~Shape() = default;
    virtual // typeid of a type, or of a non-polymorphic object, is fine.
const char *name() const { return "shape"; }
};

// A class that is not polymorphic.
struct Point {
    int x;
};

const char *name(const Shape &shape, const Point &point)
{
    static_cast<void>(typeid(Shape));
    static_cast<void>(typeid(point));
    return shape.name();
}

}  // namespace example
