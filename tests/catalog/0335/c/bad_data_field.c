struct field_point {
    int x;
    int y;
};

int field_sum_later(int x, int y)
{
    struct field_point *point;
    {
        struct field_point local;
        local.x = x;
        local.y = y;
        point = &local;
    }
    return point->x + point->y;
}
