int lambda_copy(int value)
{
    auto pass = [](const int &input) { return input; };
    return pass(value);
}
