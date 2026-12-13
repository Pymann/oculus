int lambda_shift(int input)
{
    const auto shift = [](int value) {
        int offset = value % 8;
        return value + offset;
    };
    return shift(input);
}
