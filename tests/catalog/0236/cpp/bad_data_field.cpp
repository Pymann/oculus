struct Point {
    int x;
    int y;
};

void reset_point(Point point)
{
    point.x = 0;   // the parameter is a copy
    point.y = 0;
}
