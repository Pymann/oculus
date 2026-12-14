enum class Color { red = 0, green = 1, blue = 2 };

Color checked_color(int code)
{
    if ((code < 0) || (code > 2)) {
        return Color::red;
    }
    return static_cast<Color>(code);
}
