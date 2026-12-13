struct extent {
    int width;
    int height;
};

int field_area(int width)
{
    struct extent box;
    box.width = width;
    return box.width * box.height;
}
