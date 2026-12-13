enum class Level { none = 0, low = 1, high = 2 };

Level early_level(int code)
{
    if (code < 10) {
        return Level::none;
    }
    return static_cast<Level>(code);
}
