int lambda_scaled()
{
    auto times_four = [](int value) { return value * 4; };
    return times_four(1 << 30);
}
