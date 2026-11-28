namespace example {

// A polymorphic base: not copyable, so it cannot be sliced.
struct Shape {
    Shape() = default;
    Shape(const Shape &) = delete;
    Shape(Shape &&) = delete;
    Shape &operator=(const Shape &) = delete;
    Shape &operator=(Shape &&) = delete;
    virtual ~Shape() = default;
    virtual double size() const = 0;
};
struct Circle : Shape {
    double radius = 1.0;
    double size() const override { return radius; }
};

// Works through the base interface.
double size_of(const Shape &shape) { return shape.size(); }

// Converting to the base is fine; only base-to-derived casts are reported.
const Shape &as_shape(const Circle &circle)
{
    return static_cast<const Shape &>(circle);   /* upcast */
}

}  // namespace example
