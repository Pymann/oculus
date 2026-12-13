enum class Shape { point = 0, line = 1, area = 2 };

Shape switch_shape(char tag)
{
    int code = 0;
    switch (tag) {
    case 'l':
        code = 1;
        break;
    case 'a':
        code = 2;
        break;
    case 'v':
        code = 3;
        break;
    default:
        break;
    }
    return static_cast<Shape>(code);
}
