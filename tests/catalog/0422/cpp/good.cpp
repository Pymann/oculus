struct Shape {
    virtual ~Shape() {}
};

struct Circle : Shape {
    double radius = 1.0;
};

double radius_or_zero(Shape &shape)
{
    Circle *circle = dynamic_cast<Circle *>(&shape);
    return (circle != nullptr) ? circle->radius : 0.0;
}

int *fresh_counter()
{
    int *counter = new int(0);   /* throwing new never yields null */
    *counter = 1;
    return counter;
}
