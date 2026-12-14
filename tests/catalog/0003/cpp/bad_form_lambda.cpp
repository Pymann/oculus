static const int lambda_limit = 4;

int lambda_raise()
{
    auto raise = [](int value) { *const_cast<int *>(&lambda_limit) = value; };
    raise(8);
    return lambda_limit;
}
