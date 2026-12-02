template <typename T>
T clamp_to(T value, T low, T high)
{
    return (value < low) ? low : ((value > high) ? high : value);
}

int use() { return 0; }
