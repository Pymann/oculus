struct rect {
    int width;
    int height;
};

int field_area(struct rect *shape)
{
    return shape->width * shape->height;
}
