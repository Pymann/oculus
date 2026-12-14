int lambda_counter(int seed)
{
    auto next = [seed]() mutable { return ++seed; };
    int first = next();
    int second = next();
    return first * 10 + second;
}
