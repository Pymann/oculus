int lambda_use()
{
    int counter = 0;
    auto bump = [&counter]() {
        int *slot = &counter;
        slot[2] += 1;
    };
    bump();
    return counter;
}
