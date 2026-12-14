#define SQUARE(x) ((x) * (x))

int macro_square(int side)
{
    int area;
    area = SQUARE(side);
    area = side * 4;
    return area;
}
