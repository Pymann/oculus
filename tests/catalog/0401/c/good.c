struct point {
    int x;
    int y;
};

int second_field(const struct point *item)
{
    return item->y;
}

int last(const int *values)
{
    return values[3];   /* values points into an array at the call site */
}
