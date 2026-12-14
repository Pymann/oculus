enum class Color { red = 0, green = 1, blue = 2 };

int paint(Color color);

int loop_paint_all()
{
    int total = 0;
    for (int index = 0; index <= 3; ++index) {
        total += paint(static_cast<Color>(index));
    }
    return total;
}
