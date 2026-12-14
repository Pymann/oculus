int lambda_double(int input)
{
    auto twice = [](int value) {
        value * 2;
        return value;
    };
    return twice(input);
}
