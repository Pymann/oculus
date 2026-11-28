namespace example {

enum class Mode : int { off = 0, on = 1 };

Mode from_int(int value)
{
    return (value == 1) ? Mode::on : Mode::off;
}

Mode checked(int value)
{
    Mode result = Mode::off;
    if ((value >= 0) && (value <= 1)) {
        result = static_cast<Mode>(value);
    }
    return result;
}

}  // namespace example
