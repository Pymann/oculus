enum class Shape { point = 0, line = 1, area = 2 };

Shape switch_good_shape(char tag)
{
    switch (tag) {
    case 'l':
        return Shape::line;
    case 'a':
        return Shape::area;
    default:
        return Shape::point;
    }
}
