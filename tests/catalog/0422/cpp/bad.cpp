struct Shape {
    virtual ~Shape() {}
};

struct Circle : Shape {
    double radius = 1.0;
};

double radius_of(Shape &shape)
{
    Circle *circle = dynamic_cast<Circle *>(&shape);
    return circle->radius;
}
