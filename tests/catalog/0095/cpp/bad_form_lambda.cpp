int lambda_combine(int seed)
{
    auto mix = [&seed](int left, int right) { return left * 10 + right; };
    return mix(++seed, seed);
}
