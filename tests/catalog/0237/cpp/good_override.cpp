struct Shape {
    virtual ~Shape() = default;
    virtual int corners() const = 0;
};

struct Square : Shape {
    int corners() const override { return 4; }   // called through Shape
};

int count(const Shape &shape)
{
    return shape.corners();
}
