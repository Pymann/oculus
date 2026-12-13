struct Point {
    int x;
    int y;
};

int struct_length(int dx, int dy)
{
    Point origin = {0, 0};
    return dx * dx + dy * dy;
}
