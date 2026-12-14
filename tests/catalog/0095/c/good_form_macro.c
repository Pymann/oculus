#define SQUARE(value) ((value) * (value))

int macro_area(int side)
{
    side++;
    return SQUARE(side);
}
