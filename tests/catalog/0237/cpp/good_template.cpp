static int widen(int value)
{
    return value * 4;
}

template <typename T>
int scaled(T value)
{
    return widen(value);
}

int use_scaled()
{
    return scaled(2);
}
