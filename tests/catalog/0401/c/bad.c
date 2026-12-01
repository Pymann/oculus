struct point {
    int x;
    int y;
};

int second_field(struct point *item)
{
    int *field = &item->x;
    return *(field + 1);
}
