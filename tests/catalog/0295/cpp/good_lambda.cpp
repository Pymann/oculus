int twice_all()
{
    auto twice = [](auto value) { return value * 2; };
    return twice(4);
}
