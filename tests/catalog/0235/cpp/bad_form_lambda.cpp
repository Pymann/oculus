int lambda_apply(int input)
{
    auto adjust = [](int value) {
        int offset = 5;
        return value + 5;
    };
    return adjust(input);
}
