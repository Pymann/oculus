struct point {
    int x;
    int y;
};

static int sum(void)
{
    const struct point corners[2] = { { 0, 0 }, { 1, 1 } };
    const struct point origin = { 0 };
    const int matrix[2][2] = { { 1, 0 }, { 0, 1 } };
    return corners[1].x + origin.y + matrix[0][0];
}
