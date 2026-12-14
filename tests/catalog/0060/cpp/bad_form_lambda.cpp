int lambda_scale(int input)
{
    auto scale = [](int value) {
        int factor;
        if (value > 10) {
            factor = 2;
        }
        return value * factor;
    };
    return scale(input);
}
