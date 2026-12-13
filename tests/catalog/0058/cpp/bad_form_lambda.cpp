int lambda_twice(int input)
{
    auto twice = [](int &value) { return value * 2; };
    return twice(input);
}
