int lambda_use(int value)
{
    auto pass = [](const int &input) -> const int & { return input; };
    return pass(value);
}
